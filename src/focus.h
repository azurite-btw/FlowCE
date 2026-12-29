// focus.h - the Focus interface of the console (focus.cc, notes/ui): the expression being edited
// large and centered, past calculations stacked above it. It only draws: editing, history
// navigation and evaluation stay the console's (console.cc).
#ifndef FOCUS_H
#define FOCUS_H
#include "ui_gfx.h"

#ifdef __cplusplus
extern "C" {
#endif
#define focus_on 1 // for giac's kdisplay.cc
#define FOCUS_SB 16
#define FOCUS_MB 22
#define FLOWCE_VERSION "3.0" // the step-by-step build (FlowCE; its packs picked at build time, makefile)
void focus_status(void);                // status bar (statusline / statusflags in focus mode)
void focus_status_msg(const char * msg); // a message in the status bar ("computing...")
int focus_trig(void); // getkey: a TI-83 Premium CE's trig key, the six functions to choose (0: none)
void focus_idle(int away); // getkey, idle for a few seconds (away: for most of a minute): slow refreshes (battery)
void focus_wake(void); // getkey, turned on after 2nd ON at the console: the start screen again
void focus_warm(void); // getkey at the console, idle: the menus' previews laid out ahead (focus_menu.cc)
#ifdef FLOWCE_EVO
extern char getkey_text; // k_csdk.c: the next GetKey is a text field's, a held character repeats there
#define TEXT_FIELD getkey_text = 1;
#else
#define TEXT_FIELD
#endif
extern volatile char getkey_console; // k_csdk.c: set while the console itself waits for a key
#ifdef __cplusplus
}

struct mi_metrics;
void focus_init();                      // palette; call once the LCD is in 8 bpp
void focus_disp(int redraw_mode);       // Console_Disp: bit 0 = everything, else the edit line
void focus_bar(int keyflag);            // the F-key bar (keyflag: 1 = 2nd, 4/8 = alpha)
void focus_evaluated();                 // after an evaluation: the result is shown large
void focus_disp_later();                // the same as focus_disp(1), at once only if the calculation lasts
void focus_busy(int on);                // a calculation starts (1; >1: dots at that row at once) / ends (0)
bool focus_busy_tick();                 // giac's control_c_hook while calculating: "Calculating"
int focus_clear_hero();                 // CLEAR on an empty edit line: 1 if it hid the result
int focus_act();                        // (DeltaCE) the action row's action selected (-1: none or no row)
int focus_act_select(int k);            // selects action k of the row (-1: none); 0 if no row is shown
const mi_metrics & focus_metrics();     // metrics of the edit line as drawn (caret moves)
int focus_result_line();                // the output line F4 cycles (selected, or shown large); -1
void focus_repaint(int y0, int y1);     // repaints stage rows [y0, y1) from the model
int focus_hist_line(int dir);           // history by calculations: the line for up/down/left/right
// a card over the dimmed stage: a title, n choices; returns the index chosen, -1 if cancelled
int focus_choose(const char * title, const char * const * labels, int n);
// a list card under a title (0: none) for KhiCAS's own menus (doMenu); a long list scrolls.
// sel: the item selected first. Returns the item chosen, -1 if cancelled.
// syms: a column of symbols before the labels (==, %: the program editor's menus), drawn large
int focus_list(const char * title, const char * const * labels, int n, int sel, const char * const * hints = 0, const char * const * syms = 0);
void focus_note(const char * title, const char * text); // a message, on a page; the caller reads the key
// About, Shortcuts: a text to read; fk: F1-F5 close it too. Returns the key that closed it
int focus_text(const char * title, const char * text, int fk = 0);
void focus_splash(int first);           // the start screen (first: tips, "press any key")
// giac's debugger's screen: lines[n] ("12:instruction") around the current one (cur),
// the watched variables watch[nw]; its keys on the bar
void focus_debug(const char * const * lines, int n, int cur, const char * const * watch, int nw);
// the graph's table of values: head[ncol], cells row by row, hint on the last line
void focus_table(const char * const * head, int ncol, const char * const * cells, int nrow, const char * = 0); // (the last: giac's kdisplay names its keys, not shown)
// focus_prompt(title, label, std::string & s, numeric): a value prompt (KhiCAS's inputline) as
// a page, KEY_CTRL_EXE or KEY_CTRL_EXIT (declared where std::string is known: console.cc)
// KhiCAS's F-key menus (console_menu) as cards: idx = key - F1 after console_menu's renumbering.
// Returns the entry chosen, -1 if cancelled, -2 - j to open menu j instead.
int focus_fmenu(int idx, const char * const * entries, int n);
const char * focus_matrix_new(void); // its size asked: [[,],[,]], 0 if cancelled
extern int focus_view;                  // 1 while another view (the graph) owns the screen: popovers
                                        // do not repaint the console when they close
void focus_bar_redraw();                // repaints the F-key bar
void focus_bar_reset();                 // repaints the F-key bar, plain layer
void focus_invalidate();                // the next focus_disp repaints everything (after a full-screen view)
bool focus_forms_warm();                // idle: whether F4 has forms of the answer shown, its hint drawn
bool focus_hint_warm();                 // idle: the empty line's keys, under a history
bool focus_peek_warm();                 // idle: the hint of the history entry selected (its steps)
int focus_hist_warm();                  // idle: one more history entry measured ahead (0: none left)
void focus_layouts_free();              // memory is short
extern const char * focus_msg_next;     // a message for the console's next key wait (it starts with a clean status bar)
void focus_status_keep(const char * msg); // a message now and there, until a key (0: none)
void focus_hist_load();                 // the restored history's entries, before the first paint
void focus_splash_exit();               // the start screen's way out (then the console fades in)
void focus_fade_in();                   // focus_disp: the console faded in after focus_splash_exit
extern bool focus_hold;                 // no console painting (the start screen while the session loads)
void focus_status_label(const char * s); // a view's label in the status bar ("COMMANDS"); 0: the console's
void focus_tab_ground(int i, int bank); // tab i without its word
extern int focus_card_key; // the tab's key it was closed by, 0: none
int focus_card_list(int col, const char * word, const char * const * maths, const char * const * labels, const char * const * hints, int n, int sel);
void focus_graph_points(const float * x, const float * y, int n); // (DeltaCE) data points the next graph draws with its curves (a copy; n = 0: none)
void focus_stats();                     // (DeltaCE) statistics: data, a column's statistics, fitted curves (focus_stats.cc)
void focus_prob();                      // (DeltaCE) probability: distributions, inverses, one-sample intervals and tests (focus_stats.cc)
int focus_graph_input(const char * in); // (DeltaCE) plot, plotparam, plotpolar, plotfield, plotode: the graph screen (focus_graph.cc); 0: not a plot, -1: one it cannot draw
void focus_tab(int i, int on, int bank); // the standard layer's tab of F-key i (on: its menu is open)
int focus_bar_layer();
void focus_bar_tabs(const char * const * labels, int on); // the F-key bar as 5 text tabs, tab on selected
// a key (a word, or ^ v < > for a triangle) and what it does, in the scene's color c, from x, the text's
// baseline at base; the x of the next one (draw 0: only that)
int focus_key_hint(int x, int base, const char * k, const char * label, int c = UC_SUB, int draw = 1);
void focus_text_wrapped(const char * s, int top, int bot, int w); // a text centered in rows [top, bot), 4 lines at most

// focus_menu.cc: F1-F5 and the math key open a page over the stage. Returns FA_NONE
// (closed), FA_INSERT with the template to insert (*text, then the caret back *back chars), or
// an action for the console.
enum { FA_NONE, FA_INSERT, FA_CATALOG, FA_PLOT, FA_FILE, FA_CLEAR, FA_GRAPH, FA_THEME, FA_STATS, FA_PROB, FA_APPS, FA_VEC, FA_VAPPS, FA_QUIT, FA_RUN, FA_VALUE, FA_DQ, FA_AAPPS, FA_CB, FA_PW, FA_IV, FA_SQ, FA_LN, FA_MATRIX };
// FA_RUN: *text is a calculation to run (an application's form, the calculus card's Applications),
// which took the line typed when the menu opened (focus_form_line, set by the console)
extern const char * focus_form_line;
// the edit line as drawn (a menu function's argument, its name in the status bar: focus.cc fn_view)
int focus_move(const char * s, int caret, int dir); // mi_move on it
bool focus_fn_key(char * s, int cap, int * caret, int key); // a comma or a closing bracket where
bool focus_fn_del(char * s, int * caret); // ... DEL where only it knows the line as drawn
bool focus_fn_drop(char * s, int * caret); // 2nd clear: the function goes, its expression stays
int focus_fn_named(const char * s);                       // s starts with such a call: 1; 2: one for a whole line, factor(...
int focus_fn_arg(const char * s, int * off, int * n);     // a line shown by its name: what is shown; 2: a system; 0: not such a line
int focus_fn_end(const char * s, bool start = false);      // s such a call: the end of what is drawn of it, else -1
int focus_theme();                     // the theme (of ui_themes, ui_gfx.h)
void focus_set_theme(int i);           // theme i at once (the palette), saved in the appvar FocusUI
int focus_popover(int key, const char ** text, int * back);

// focus_catalog.cc: the command search. query: initial text (the word before the caret), may be
// empty. Returns 1 and fills out (0-terminated, at most outsize bytes) with the text to insert,
// or 0 when cancelled. On return the console redraws everything (Console_Disp(1)).
int focus_catalog(const char * query, char * out, int outsize);
// a call's template from its catalog signature: "irem(" -> "irem(,)", a box per required argument,
// lists with their brackets (linsolve([],[])). Returns its length, *caret (may be 0) the offset
// of the first box; 0 if the command has none.
int focus_call_template(const char * s, char * out, int outsize, int * caret);
// the name of argument i of a call to name[0,n) (the edit line's empty boxes): its length, 0 if none
int focus_arg_label(const char * name, int n, int i, const char ** label);
// the catalog entry of the call the caret is in (2 or more arguments), -1 if none; its help line:
// the first sentence of its description and its example
int focus_call_entry(const char * s, int caret);
void focus_entry_help(int e, char * desc, int dsize, char * ex, int esize);
// focus_steps.cc (the steps build): 1 if the steps screen explains the calculation typed as s (a
// derivative or an integral; ans: its answer, as shown, when known: a division whose factor
// cancelled); the steps screen for it (ans: its answer, as shown). focus.cc: that calculation when
// it is shown large with its answer (*ans; Enter on the empty line opens its steps), else 0.
int focus_steps_able(const char * s, const char * ans = 0);
void focus_steps_none(const char * s); // (its steps failed: the chip goes)
void focus_steps(const char * in, const char * ans);
int focus_analyze(const char * in);     // DeltaCE: a function's analysis (analyze.cc) on the steps' page
const char * focus_steps_input(const char ** ans);
const char * focus_steps_at(int l, const char ** ans);
bool focus_is_text(const char * s);           // an answer in words
bool console_error_text(const char * s);      // console.cc: a calculation that failed
#endif
#endif
