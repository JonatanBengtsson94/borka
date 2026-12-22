mod terminal;
mod vars;

pub(crate) use terminal::Terminal;
pub use vars::{Var, VarValue, Vars};

use bevy_ecs::prelude::*;
use bevy_ecs::system::SystemId;
use std::collections::BTreeMap;

/// What a console command answers: a message, or why it failed.
pub type CommandResult = Result<String, String>;

struct Command {
    description: &'static str,
    system: SystemId<In<String>, CommandResult>,
}

#[derive(Resource, Default)]
pub(crate) struct Console {
    commands: BTreeMap<&'static str, Command>,
}

pub(crate) fn add_command<M>(
    world: &mut World,
    name: &'static str,
    description: &'static str,
    system: impl IntoSystem<In<String>, CommandResult, M> + 'static,
) {
    assert!(is_valid_name(name), "\"{name}\" cannot name a command");
    assert!(name != "help" && name != "var", "\"{name}\" is built in");

    let system = world.register_system(system);
    let command = Command {
        description,
        system,
    };
    let previous = world
        .resource_mut::<Console>()
        .commands
        .insert(name, command);
    assert!(previous.is_none(), "command \"{name}\" is added twice");
    log::debug!("Added console command {name}");
}

pub(crate) fn execute(world: &mut World, line: &str) -> CommandResult {
    let line = line.trim();
    log::trace!("Executing console line \"{line}\"");

    let (name, arguments) = line.split_once(' ').unwrap_or((line, ""));
    let arguments = arguments.trim();
    match name {
        "" => Ok(String::new()),
        "help" => Ok(help(world.resource::<Console>())),
        "var" => world.resource_mut::<Vars>().execute(arguments),
        _ => {
            let Some(command) = world.resource::<Console>().commands.get(name) else {
                return Err(format!("Unknown command \"{name}\", try \"help\""));
            };
            world
                .run_system_with(command.system, arguments.to_string())
                .unwrap_or_else(|error| Err(format!("Could not run \"{name}\": {error}")))
        }
    }
}

fn help(console: &Console) -> String {
    let mut lines = vec![
        "help - Show this list".to_string(),
        "var list - Show every variable".to_string(),
        "var <name> - Show a variable".to_string(),
        "var <name>=<value> - Set a variable".to_string(),
        "var <name> reset - Restore a variable to its default".to_string(),
    ];
    for (name, command) in &console.commands {
        lines.push(format!("{name} - {}", command.description));
    }
    lines.join("\n")
}

fn is_valid_name(name: &str) -> bool {
    !name.is_empty() && name != "list" && !name.contains(|c: char| c.is_whitespace() || c == '=')
}
