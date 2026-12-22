#include "pch.h"

#include "borka_event.h"
#include "borka_log.h"
#include "event/br_event.h"
#include "window/br_window.h"
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>

#define MAX_KEYCODE 127

struct BrWindow {
  int width;
  int height;
  bool keys_held[MAX_KEYCODE + 1];
};

typedef struct {
  const char *code;
  int keycode;
} KeyMapping;

// Physical keys, named by their place on a US keyboard whatever the layout, to
// evdev keycodes. Keys that are left out stay with the browser, such as F5.
static const KeyMapping KEY_MAPPINGS[] = {
    {"Escape", 1},        {"Digit1", 2},       {"Digit2", 3},
    {"Digit3", 4},        {"Digit4", 5},       {"Digit5", 6},
    {"Digit6", 7},        {"Digit7", 8},       {"Digit8", 9},
    {"Digit9", 10},       {"Digit0", 11},      {"Minus", 12},
    {"Equal", 13},        {"Backspace", 14},   {"KeyQ", 16},
    {"KeyW", 17},         {"KeyE", 18},        {"KeyR", 19},
    {"KeyT", 20},         {"KeyY", 21},        {"KeyU", 22},
    {"KeyI", 23},         {"KeyO", 24},        {"KeyP", 25},
    {"BracketLeft", 26},  {"BracketRight", 27}, {"Enter", 28},
    {"ControlLeft", 29},  {"KeyA", 30},        {"KeyS", 31},
    {"KeyD", 32},         {"KeyF", 33},        {"KeyG", 34},
    {"KeyH", 35},         {"KeyJ", 36},        {"KeyK", 37},
    {"KeyL", 38},         {"Semicolon", 39},   {"Quote", 40},
    {"Backquote", 41},    {"ShiftLeft", 42},   {"Backslash", 43},
    {"KeyZ", 44},         {"KeyX", 45},        {"KeyC", 46},
    {"KeyV", 47},         {"KeyB", 48},        {"KeyN", 49},
    {"KeyM", 50},         {"Comma", 51},       {"Period", 52},
    {"Slash", 53},        {"ShiftRight", 54},  {"AltLeft", 56},
    {"Space", 57},        {"IntlBackslash", 86}, {"ControlRight", 97},
    {"AltRight", 100},    {"ArrowUp", 103},    {"ArrowLeft", 105},
    {"ArrowRight", 106},  {"ArrowDown", 108},
};

// Scales the canvas by the largest whole number that fits the page, or shrinks
// it if the page is too small, and centers it. Counted in device pixels, since
// a display scaled to e.g. 150% would otherwise make some game pixels larger
// than others.
//
// Does nothing if the page is unchanged. Called every frame, because there is
// no reliable event for when the page moves to a display with another pixel
// density.
EM_JS(void, canvas_fit, (void), {
  const ratio = window.devicePixelRatio;
  const page = [window.innerWidth, window.innerHeight, ratio].join(" ");
  if (page == Module.fittedPage) return;
  Module.fittedPage = page;

  const canvas = Module["canvas"];
  const width = window.innerWidth * ratio;
  const height = window.innerHeight * ratio;
  let scale = Math.min(width / canvas.width, height / canvas.height);
  // The page's size is rounded, so an exact fit can come out just below a whole
  // number.
  if (scale > 1) scale = Math.floor(scale + 0.01);
  const left = Math.floor((width - canvas.width * scale) / 2);
  const top = Math.floor((height - canvas.height * scale) / 2);
  canvas.style.width = (canvas.width * scale) / ratio + "px";
  canvas.style.height = (canvas.height * scale) / ratio + "px";
  canvas.style.left = Math.max(left, 0) / ratio + "px";
  canvas.style.top = Math.max(top, 0) / ratio + "px";
});

static int find_keycode(const char *code) {
  size_t length = sizeof(KEY_MAPPINGS) / sizeof(KEY_MAPPINGS[0]);
  for (size_t i = 0; i < length; i++) {
    if (strcmp(KEY_MAPPINGS[i].code, code) == 0)
      return KEY_MAPPINGS[i].keycode;
  }
  return -1;
}

static void set_key(BrWindow *window, int keycode, bool held) {
  if (window->keys_held[keycode] == held)
    return;
  window->keys_held[keycode] = held;

  BrEvent e = {.type = BR_EVENT_KEY_RELEASED, .data.keycode = keycode};
  if (held)
    e.type = BR_EVENT_KEY_PRESSED;
  br_event_push(&e);
}

static void release_keys(BrWindow *window) {
  for (int keycode = 0; keycode <= MAX_KEYCODE; keycode++)
    set_key(window, keycode, false);
}

// Returns whether to stop the browser from handling the key as well, e.g. from
// scrolling the page on space.
static bool on_key(int type, const EmscriptenKeyboardEvent *e, void *data) {
  BrWindow *window = data;
  bool pressed = type == EMSCRIPTEN_EVENT_KEYDOWN;

  // macOS does not report keys released while Cmd is held. Ignore presses in
  // the meantime, and assume that everything was released in the end.
  bool is_meta =
      strcmp(e->code, "MetaLeft") == 0 || strcmp(e->code, "MetaRight") == 0;
  if (is_meta && !pressed)
    release_keys(window);
  if (pressed && e->metaKey)
    return false;

  int keycode = find_keycode(e->code);
  if (keycode < 0) {
    BR_LOG_TRACE("Ignoring unmapped key %s", e->code);
    return false;
  }

  set_key(window, keycode, pressed);
  return !e->ctrlKey && !e->altKey && !e->metaKey;
}

// The page is not told about keys released while something else has focus.
static bool on_blur(int type, const EmscriptenFocusEvent *e, void *data) {
  (void)type;
  (void)e;

  BR_LOG_DEBUG("Page lost focus, releasing held keys");
  release_keys(data);
  return false;
}

BrWindow *br_window_create(const char *title, int width, int height) {
  assert(title);
  assert(width > 0 && height > 0);

  BrWindow *window = calloc(1, sizeof(BrWindow));
  if (!window) {
    BR_LOG_ERROR("Failed to allocate window");
    return NULL;
  }
  window->width = width;
  window->height = height;

  if (emscripten_set_canvas_element_size("#canvas", width, height) !=
      EMSCRIPTEN_RESULT_SUCCESS) {
    BR_LOG_ERROR("The page has no canvas to draw on");
    free(window);
    return NULL;
  }
  emscripten_set_window_title(title);

  const char *target = EMSCRIPTEN_EVENT_TARGET_WINDOW;
  emscripten_set_keydown_callback(target, window, true, on_key);
  emscripten_set_keyup_callback(target, window, true, on_key);
  emscripten_set_blur_callback(target, window, true, on_blur);

  BR_LOG_INFO("Window instance created");
  return window;
}

void br_window_destroy(BrWindow *window) {
  if (!window)
    return;
  emscripten_html5_remove_all_event_listeners();
  free(window);
  BR_LOG_INFO("Window instance destroyed");
}

BrVec2 br_window_get_size(const BrWindow *window) {
  assert(window);
  return (BrVec2){window->width, window->height};
}

bool br_window_poll_events(BrWindow *window, BrEvent *out_event) {
  assert(window);
  assert(out_event);
  (void)window;

  // The browser has already called the listeners above between frames.
  if (br_event_poll(out_event))
    return true;

  canvas_fit();
  return false;
}
