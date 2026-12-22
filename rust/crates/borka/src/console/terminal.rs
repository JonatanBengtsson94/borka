use std::sync::mpsc::{self, Receiver, Sender};
use std::thread;

/// Reads lines typed in the terminal the game was started from, on a thread of
/// its own since reading blocks.
pub(crate) struct Terminal {
    lines: Receiver<String>,
}

impl Terminal {
    pub(crate) fn open() -> Self {
        let (sender, lines) = mpsc::channel();
        let spawned = thread::Builder::new()
            .name("console".into())
            .spawn(move || read_lines(&sender));
        if let Err(error) = spawned {
            log::warn!("Console cannot read the terminal: {error}");
        }
        Self { lines }
    }

    pub(crate) fn lines(&self) -> impl Iterator<Item = String> + '_ {
        self.lines.try_iter()
    }
}

#[cfg(not(unix))]
fn read_lines(sender: &Sender<String>) {
    for line in std::io::stdin().lines().map_while(Result::ok) {
        if sender.send(line).is_err() {
            return;
        }
    }
}

#[cfg(unix)]
fn read_lines(sender: &Sender<String>) {
    use rustix::event::{PollFd, PollFlags, poll};
    use rustix::io::Errno;
    use rustix::stdio::stdin;
    use std::time::Duration;

    let mut pending = Vec::new();
    let mut buffer = [0; 1024];
    loop {
        // Not std's buffered reader, since poll cannot see lines waiting in it.
        let mut stdin_ready = [PollFd::from_borrowed_fd(stdin(), PollFlags::IN)];
        match poll(&mut stdin_ready, None) {
            Ok(_) => {}
            Err(Errno::INTR) => continue,
            Err(error) => {
                log::warn!("Console cannot wait for the terminal: {error}");
                return;
            }
        }

        if in_background() {
            thread::sleep(Duration::from_millis(200));
            continue;
        }

        match rustix::io::read(stdin(), &mut buffer) {
            Ok(0) => break,
            Ok(length) => pending.extend_from_slice(&buffer[..length]),
            Err(Errno::INTR | Errno::AGAIN) => continue,
            Err(error) => {
                log::warn!("Console cannot read the terminal: {error}");
                return;
            }
        }
        while let Some(end) = pending.iter().position(|&byte| byte == b'\n') {
            let line: Vec<u8> = pending.drain(..=end).collect();
            if sender
                .send(String::from_utf8_lossy(&line).into_owned())
                .is_err()
            {
                return;
            }
        }
    }

    log::debug!("Terminal is closed, the console stops reading it");
    // The last line of piped input may lack a newline.
    let _ = sender.send(String::from_utf8_lossy(&pending).into_owned());
}

// Reading the terminal from a background job (./game &) makes the kernel stop
// the whole process.
#[cfg(unix)]
fn in_background() -> bool {
    use rustix::stdio::stdin;
    use rustix::termios::{isatty, tcgetpgrp};

    isatty(stdin()) && tcgetpgrp(stdin()).is_ok_and(|group| group != rustix::process::getpgrp())
}
