//#define DBG 0
#define WITH_LCDMALLOC 1

#include <string>
#include <stdlib.h>
#include <giac/giacPCH.h>
#include <giac/input_parser.h>
#include "calc.h"
#include <sys/lcd.h>
#include <ti/vars.h>
#include <ti/info.h>

#include "console.h"
#include "menuGUI.h"
#include "textGUI.h"
#include "file.h"
#include "main.h"
#include "focus.h"
#include "answer.h"
#include <giac/kdisplay.h>
#if !defined std
#define std ustl
#endif
using namespace std;

#define EXPR_BUF_SIZE 256
#define GIAC_HISTORY_SIZE 2
#define GIAC_HISTORY_MAX_TAILLE 32

bool freeze=false,freezeturtle=false;
size_t pythonjs_stack_size=20*1024,pythonjs_heap_size=max_heap_size*3*1024/4;
static int xcas_python_eval=0;
char * pythonjs_static_heap=nullptr;
char * python_heap=nullptr;
extern giac::context * contextptr;
giac::context * contextptr=nullptr;
namespace giac { extern bool (*control_c_hook)(); } // kglobal.cc: called by each check for ON
extern "C" {
  extern int execution_in_progress_py;
  extern volatile int ctrl_c_py;
  //void set_abort_py();
  //void clear_abort_py();
}

void python_free(){
  if (!python_heap) return;
  mp_deinit();
  if (!pythonjs_static_heap){
    if ( ((size_t) python_heap)>1)
      free(python_heap);
  }
  python_heap=nullptr;
}

int python_init(int stack_size,int heap_size){
  python_free();
  // python_heap=micropy_init(8192,16384);
  //string s(("Heap "+print_INT_(heap_size/1024)+"K MicroPython not available"));
  //Console_Output((const Char *)s.c_str());
  //os_draw_string_medium(0,180,COLOR_BLACK,COLOR_WHITE,s.c_str(),false);
  //dConsolePut(s.c_str());
  //Console_NewLine(LINE_TYPE_OUTPUT,1);
  Console_Disp(1);
  python_heap=micropy_init(stack_size,heap_size);
  //confirm("heap","init");
  if (!python_heap)
    return 0;
  return 1;
}

int micropy_ck_eval(const char *line){
  freeze=false; freezeturtle=false;
  if (python_heap && line[0]==0)
    return 1;
  if (!python_heap){
    python_init(pythonjs_stack_size,pythonjs_heap_size);
  }
  if (!python_heap){
    return RAND_MAX;
  }
  ctrl_c_py=0;
  execution_in_progress_py = 1;
  const int res= micropy_eval(line);
  execution_in_progress_py = 0;
  if (ctrl_c_py & 1){
    confirm("Interrupted","F1/F5: ok",""); // insure ON has been removed from keyboard buffer
  }  
  //while (1) { int key; ck_getkey(&key); if (key==KEY_CTRL_EXIT) break; }
  return res;
}

int select_item(const char ** ptr,const char * title,bool askfor1){
  int nitems=0;
  for (const char ** p=ptr;*p;++p)
    ++nitems;
  if (nitems==0 || nitems>=256)
    return -1;
  if (!askfor1 && nitems==1)
    return 0;
  MenuItem smallmenuitems[nitems];
  for (int i=0;i<nitems;++i){
    smallmenuitems[i].text=(char *) ptr[i];
  }
  Menu smallmenu;
  smallmenu.numitems=nitems; 
  smallmenu.items=smallmenuitems;
  smallmenu.height=nitems>=11?12:nitems+1;
  smallmenu.scrollbar=1;
  smallmenu.scrollout=1;
  smallmenu.title = (char*) title;
  //MsgBoxPush(5);
  const int sres = doMenu(&smallmenu);
  //MsgBoxPop();
  if (sres!=MENU_RETURN_SELECTION && sres!=KEY_CTRL_EXE)
    return -1;
  return smallmenu.selection-1;
}

int fileBrowser(char * filename, const char * ext, const char * title){
  constexpr const int N=32;
  const char * filenames[N]={nullptr};
  //dbg_printf("fileBrowser ext=%s title=%s\n",ext,title);
  int res=os_file_browser(filenames,N,ext,2);
  if (res<=0 || res>=N){
    if (res<=0)
      focus_status_keep("No file");
    return 0;
  }
  res=select_item(filenames,title,/* ask for even if 1 file avail*/ true);
  //dbg_printf("fileBrowser %i\n",res);
  if (res<0)
    return 0;
  strcpy(filename,filenames[res]);
  //dbg_printf("fileBrowser %s\n",filename);
  return 1;
}

int process_freeze(){
  if (freezeturtle){
    displaylogo();
    freezeturtle=false;
    return 1;
  }
  if (freeze){
    freeze=false;
    int key;
    ck_getkey(&key);
    return 1;
  }
  return 0;
}    

// extern U ** mem;
// extern unsigned int **free_stack;

// #define SYMBOLSSTATEFILE (char*)"\\\\fls0\\lastvar.py"
  
static char varbuf[128];
const char * select_var(){
  giac::gen g(giac::_VARS(0,contextptr));
  if (g.type!=giac::_VECT)
    return "";
  giac::vecteur & v=*g._VECTptr;
  vector<MenuItem> smallmenuitems_v(v.size()+4); // (no variable-length array: the CE toolchain v15 frame bias miscompiles them)
  MenuItem * smallmenuitems=&smallmenuitems_v.front();
  vector<std::string> vs(v.size()+1);
  int i,total=0;
  constexpr const char typ[]="idzDcpiveSfEsFRmuMwgPF";
  for (i=0;i<v.size();++i){
    vs[i]=v[i].print(contextptr);
    if (v[i].type==giac::_IDNT){
      giac::gen w;
      v[i]._IDNTptr->in_eval(0,v[i],w,contextptr,true);
      //vector<int> vi(9); tailles(w,vi); total += vi[8]; vs[i] += " ~"; vs[i] += giac::print_INT_(vi[8]);
      vs[i] += ',';
      vs[i] += typ[w.type];
    }
    smallmenuitems[i].text=(char *) vs[i].c_str();
  }
  // total += sizeof(giac::context)+contextptr->tabptr->capacity()*(sizeof(const char *)+sizeof(giac::gen)+8)+bytesize(giac::history_in(contextptr))+bytesize(giac::history_out(contextptr));
  vs[i]="Delete a variable ("+giac::print_INT_(total)+" B used)";
  smallmenuitems[i].text=(char *)vs[i].c_str();
  smallmenuitems[i+1].text=(char *)"Assume something of one";
  smallmenuitems[i+2].text=(char *)"Delete all variables";
  Menu smallmenu;
  smallmenu.numitems=v.size()+3;
  smallmenu.items=smallmenuitems;
  smallmenu.height=12;
  smallmenu.scrollbar=1;
  smallmenu.scrollout=1;
  int freemem=(int)malloc(0xffffff);
  string title=("Variables, "+giac::print_INT_(freemem/1024)+" KB free");
  smallmenu.title = (char*) title.c_str();
  //MsgBoxPush(5);
  int sres = doMenu(&smallmenu);
  //MsgBoxPop();
  if (smallmenu.selection && smallmenu.selection<=v.size() && (sres==MENU_RETURN_SELECTION || sres==KEY_CTRL_DEL)){
    g=v[smallmenu.selection-1];
    if (sres==KEY_CTRL_DEL)
      g=giac::symbolic(giac::at_purge,g);
    strcpy(varbuf,g.print(contextptr).c_str());
    return varbuf;
  }
  if (sres==MENU_RETURN_SELECTION){
    if (smallmenu.selection==1+v.size())
      return "purge(";
    if (smallmenu.selection==2+v.size())
      return "assume(";
    if (smallmenu.selection==3+v.size())
      return "restart";
  }
  return "";  
}  

//const char * keywords[]={"do","faire","for","if","return","while"}; // added to lexer_tab_int.h

  constexpr char const * const python_keywords[] = {   // List of known giac keywords...
    "False",
    "None",
    "True",
    "and",
    "break",
    "continue",
    "def",
    "default",
    "elif",
    "else",
    "except",
    "for",
    "from",
    "global",
    "if",
    "import",
    "not",
    "or",
    "return",
    "throw",
    "try",
    "while",
    "xor",
    "yield",
  };
  constexpr char const * const python_builtins[]={
    "NoneType",
    "__call__",
    "__class__",
    "__delitem__",
    "__dir__", 
    "__enter__",
    "__exit__",
    "__getattr__",
    "__getitem__",
    "__hash__",
    "__init__",
    "__int__",
    "__iter__",
    "__len__",
    "__main__",
    "__module__",
    "__name__",
    "__new__",
    "__next__",
    "__qualname__",
    "__repr__",
    "__setitem__",
    "__str__",
    "abs",
    "all",
    "any",
    "append",
    "args",
    "bool",
    "builtins",
    "bytearray",
    "bytecode",
    "bytes",
    "callable",
    "chr",
    "classmethod",
    "complex",
    "dict",
    "dir",
    "divmod",
    "eval",
    "exec",
    "float",
    "format",
    "getattr",
    "globals",
    "hasattr",
    "hash",
    "hex",
    "id",
    "index",
    "input",
    "int",
    "iter",
    "len",
    "list",
    "locals",
    "map",
    "max",
    "min",
    "next",
    "object",
    "oct",
    "pow",
    "print",
    "range",
    "repr",
    "reversed",
    "round",
    "self",
    "set",
    "setattr",
    "sorted",
    "split",
    "str",
    "sum",
    "super",
    "tuple",
    "type",
    "zip",
  };

  int dichotomic_search(const char * const * tab,unsigned tab_size,const char * s){
    int beg=0,end=tab_size;
    // string index is always >= begin and < end
    for (;;){
      int cur = (beg + end) / 2;
      int test = strcmp(s, tab[cur]);
      if (!test)
	return cur;
      if (cur==beg)
	return -1;
      if (test>0)
	beg=cur;
      else
	end=cur;
    }
    return -1;
  }

// Out of memory (allocator_custom.c): giac is asked to stop, as if ON was pressed, and unwinds;
// oom_stop also stops its expansion and simplification loops at once (they would go on and run
// out of memory again)
extern "C" {
  extern void * oom_reserve;
  extern volatile char oom_hit, oom_soft;
  void oom_interrupt(){ giac::ctrl_c=giac::interrupted=giac::oom_stop=true; }
  void ui_strip_rearm(void); // ui_gfx.c
}
// the reserve given back when memory runs out (8 KB, OOM_RESERVE): taken again after each
// evaluation while memory allows
void oom_rearm(){ // (focus_steps.cc too)
  oom_hit=0;
  giac::oom_stop=false;
  ui_strip_rearm(); // the screen strip, if a calculation took it: the next repaint takes it again
  if (!oom_reserve){
    oom_soft=1;
    oom_reserve=malloc(8192);
    oom_soft=0;
  }
}
extern "C" { extern volatile unsigned char focus_phase; } // focus.cc: the phase probe
static int eval_stopped; // the last do_eval: 1 interrupted (ON), 2 out of memory, 3 the stack floor

// The stack: an area reserved from the OS's user memory (userMem, 0xD1A881, where the OS keeps
// the RAM variables) as a program's space is: inserted there, its size in asm_prgm_size, which
// the C runtime deletes on exit; the variables move after it meanwhile. 65,407 B when the RAM
// has room (its top at 0xD2A800, as in KhiCAS), less when it is fuller (8 KB stay free for the
// session), and with less than 32 KB free, 24 KB of FlowCE's own memory (allocator_custom.c): it
// always starts, with no message. KhiCAS used 0xD2A800 down without reserving it: with ~60 KB of
// RAM variables (programs, lists, saved sessions) the stack and the variables overwrote each other
// and the calculator reset ("Validating OS..."). giac stops above the area's bottom with "Too many
// recursion levels" (f(x):=1+x*integrate(f(t^2),t,-1,1) then f(3)): 16 KB above it in an area of
// 40 KB or more, as before (at least 24 KB for giac), else 4 KB. The deepest calculations measured
// use 9 KB (tools/emu/stackprobe.py), FlowCE's screens 7 KB.
static const size_t stack_full=0xD2A800-0xD1A881; // 65,407 B
static size_t stack_bottom;
extern "C" {
  volatile size_t flowce_stack_size __attribute__((used)); // (read by the assembly below and main's)
  volatile size_t flowce_stack_top __attribute__((used));
  void * stack_block(size_t n); // allocator_custom.c
}
static void stack_reserve(){
  volatile size_t & asm_prgm_size=*(volatile size_t *)0xD0118C;
  void * fr;
  const size_t free=os_MemChk(&fr);
  size_t n=free>=stack_full+8192?stack_full:free>8192?free-8192:0;
  if (!asm_prgm_size && n>=24576){
    flowce_stack_size=n;
    __asm__ volatile("push af\n\t" // (saved here rather than declared clobbered: the compiler takes only 16-bit names)
                     "push bc\n\t"
                     "push de\n\t"
                     "push hl\n\t"
                     "push ix\n\t"
                     "push iy\n\t"
                     "ld iy, 0xD00080\n\t" // (the OS's flags)
                     "ld hl, (_flowce_stack_size)\n\t" // InsertMem: hl bytes at de
                     "ld de, 0xD1A881\n\t"
                     "call 0x020514\n\t"
                     "pop iy\n\t"
                     "pop ix\n\t"
                     "pop hl\n\t"
                     "pop de\n\t"
                     "pop bc\n\t"
                     "pop af"
                     ::: "memory");
    asm_prgm_size=n;
    stack_bottom=0xD1A881;
  }
  else { // (or userMem already holds a program's space)
    n=24576;
    stack_bottom=(size_t)stack_block(n);
  }
  flowce_stack_top=stack_bottom+n;
}
static void stack_floor(){
  giac::stack_floor=stack_bottom+(flowce_stack_top-stack_bottom>=40960?16384:4096);
  giac::stack_hit=false;
}

void do_eval(giac::gen & g);
void do_eval(giac::gen & g){
  stack_floor();
  freeze=giac::ctrl_c=giac::kbd_interrupted=giac::interrupted=false;
  if (taille(g,64)<64)
    dbg_printf("Eval %s\n",g.print(contextptr).c_str());
  giac::set_abort();
  g=giac::eval(g,giac::eval_level(contextptr),contextptr);
  eval_stopped=giac::interrupted?(oom_hit?2:giac::stack_hit?3:1):0;
  giac::clear_abort();
  giac::ctrl_c=giac::kbd_interrupted=giac::interrupted=false;
  if (freeze){
    statuslinemsg("Screen freezed",COLOR_RED);
    getkey(0);
    freeze=false;
  }
}

bool console_python_mode(){
  return xcas_python_eval==1 || giac::python_compat(contextptr);
}

extern "C" { volatile int heap_free_probe, heap_list_probe, heap_big_probe; } // heap after the last evaluation (tools/emu)

// R3: results drawn in 2D in the console history. A result of k rows is its output line (the 1D
// text: copy, history recall and saved sessions use it) followed by k-1 LINE_TYPE_CONT lines.
// The layouts of the last drawn results are cached (parsing + layout take ~50-100 ms).
static const int H2D_CACHE=8,H2D_W=LCD_WIDTH_PX-8; // 8: the results a screen shows
static const char * h2d_key[H2D_CACHE];
static unsigned h2d_hash[H2D_CACHE];
static giac::gen * h2d_layout; // allocated on first use: a static array of gens needs a static
                               // constructor, which the app's relocation scheme cannot link
static int h2d_next;

// F4 on a result selected in the history: its next form in place, with the form's name in the
// status line (Focus: the forms chip). The forms, their order and when one is offered:
// answer.h. Each form is computed from the original text (kept in forms->orig) once per result,
// so decimal never makes the next ones inexact and a second round is instant. CLEAR or ON stops
// a slow one (back to the original).
static const char * form_line; // text of the result being cycled (its str pointer)
static answer_forms * forms;   // its forms
static int form_idx;           // the form shown: 0 the original, k form k-1 of forms->order
static bool form_none;         // F4 found no other form of it: its chip goes
const char * console_form_name="exact"; // the form of the line F4 cycles (Focus chip)
// s (a history line) is the result F4 cycles: its address, with the form's text still (a cleared
// line can give its address to the next result, whose F4 then cycled the old forms)
bool console_form_of(const char * s){
  return form_line && s==form_line && !strcmp(s,(form_idx?forms->text[form_idx-1]:forms->orig).c_str());
}
bool console_form_none(const char * s){ return form_none && console_form_of(s); }
// (DeltaCE) line s shows the check of an antiderivative (its derivative: no "+ C")
bool console_form_check(const char * s){
  return console_form_of(s) && form_idx && (forms->order[form_idx-1]==FORM_CHECK || forms->order[form_idx-1]==FORM_CHECKD);
}
static void form_busy(){ statuslinemsg("computing..."); }
// (DeltaCE) line s shows a form with steps (completed square, long division, factored): the command
// that gives it from the result, canonical_form(x^2+6*x+5), propfrac(...), factor(...); 0 for none
const char * console_form_steps(const char * s){
  static std::string * in; // (no static constructor in the app)
  if (!console_form_of(s) || !form_idx) return 0;
  const int f=forms->order[form_idx-1];
  if (f!=FORM_SQR && f!=FORM_DIV && f!=FORM_FACT) return 0;
  if (!in && !(in=new std::string)) return 0;
  *in=f==FORM_SQR?"canonical_form(":f==FORM_DIV?"propfrac(":"factor(";
  *in+=forms->orig; *in+=")";
  return in->c_str();
}
void console_cycle_form(int l){
  using namespace giac;
  if (!forms)
    forms=new answer_forms;
  stdostream * savelog=logptr(contextptr);
  logptr(0,contextptr);
  dconsole_mode=0; // giac's notes ("Warning: unable to find oo integer solutions...") are not shown
  if (!console_form_of((const char *)Line[l].str)){ // another result: its forms
    const std::string orig((const char *)Line[l].str);
    answer_forms_input=0; // (DeltaCE) its input, for the check of an antiderivative
    for (int k=l-1;k>=0 && k>=l-8;--k)
      if (Line[k].type==LINE_TYPE_INPUT){ answer_forms_input=(const char *)Line[k].str; break; }
    answer_forms_start(*forms,orig,*console_approx() && orig==console_approx_for && orig.find('=')==std::string::npos); // (not a list of solutions)
    form_idx=0;
  }
  const std::string cur((const char *)Line[l].str);
  const int was=form_idx;
  form_idx=answer_forms_next(*forms,form_idx,cur,form_busy);
  form_none=!was && !form_idx && !oom_hit && !ctrl_c && !interrupted;
  logptr(savelog,contextptr);
  dconsole_mode=1;
  const bool oom=oom_hit; // memory ran out (a huge expansion): back to the original form
  if (oom || ctrl_c || interrupted){
    ctrl_c=interrupted=false;
    form_idx=0;
  }
  const std::string & text=form_idx?forms->text[form_idx-1]:forms->orig;
  if (console_replace_result(l,text.c_str(),1))
    form_line=(const char *)Line[l].str;
  const char * name=form_idx?answer_form_names[forms->order[form_idx-1]]:"exact";
  console_form_name=name; // Focus: the forms chip
  oom_rearm();
  statuslinemsg(oom?"Out of memory":form_none?"No other form":"");
}

// f(x):=x^2+1 on one line (also typed f(x)=x^2+1): a math function, defined without giac's
// program log ("// Parsing f // Success // compiling f"). Returns the length of "f(x)", or 0.
static int simple_definition(const char * s){
  const char * p=strstr(s,":=");
  if (!p || p==s || strchr(s,'\n') || strchr(s,';'))
    return 0;
  int n=p-s;
  while (n>0 && s[n-1]==' ')
    --n;
  return (n>0 && s[n-1]==')' && strchr(s,'(') && strchr(s,'(')<p)?n:0;
}

int select_script_and_run() {
  char filename[MAX_FILENAME_SIZE+1];
  if (fileBrowser(filename, (char*)"*.py", (char *)"Run script")) 
    return run_script(filename);
  return 0;
}

// the variables and the modes as a line to evaluate at the next start
char * khicas_state(int & skipped){
  const giac::gen g(giac::_VARS(-1,contextptr));
  const int b=xcas_python_eval==1?4:python_compat(contextptr);
  python_compat(0,contextptr);
  int l=0;
  oom_soft=1;
  char * buf=(char *)malloc(128);
  oom_soft=0;
  if (buf && g.type==giac::_VECT){
    for (int i=0;i<g._VECTptr->size();++i){
      const string s((*g._VECTptr)[i].print(contextptr));
      const int n=s.size();
      oom_soft=1;
      char * p=l+n<32000?(char *)realloc(buf,l+n+128):0;
      oom_soft=0;
      if (!p){ ++skipped; continue; }
      buf=p;
      memcpy(buf+l,s.c_str(),n);
      memcpy(buf+l+n,":;\t\t",4); // (the tabs: where the loader cuts; blanks for older versions)
      l+=n+4;
    }
  }
  python_compat(b,contextptr);
  if (buf)
    sprintf(buf+l,"python_compat(%d);angle_radian(%d);with_sqrt(%d);autosimplify(%d);", // (Simplify answers: the mode key)
	    b,angle_radian(contextptr)?1:0,withsqrt(contextptr)?1:0,answer_simplify()?1:0);
  if (oom_hit) // (not the next calculation's)
    oom_rearm();
  return buf;
}

string remove_path(const string & st){
  int s=int(st.size()),i;
  for (i=s-1;i>=0;--i){
    if (st[i]=='\\')
      break;
  }
  return st.substr(i+1,s-i-1);
}

string remove_extension(const string & st){
  int s=int(st.size()),i;
  for (i=s-1;i>=0;--i){
    if (st[i]=='.')
      break;
  }
  return st.substr(0,i);
}

void save(const char * fname){
  //clear_abort();
  const string filename(remove_path(remove_extension(fname)));
  save_console_state_smem((filename+".xw").c_str()); 
  if (edptr)
    check_leave(edptr);
}

void save_session(){
  if (strcmp(session_filename,"session") && console_changed){
    std::string tmp(session_filename);
    tmp += " was modified!";
    if (confirm(tmp.c_str(),"F1: save, F5: discard changes")==KEY_CTRL_F1){
      save(session_filename);
      console_changed=0;
    }    
  }
  save("session");
  // this is only called on exit, no need to reinstall the check_execution_abort timer.
  if (edptr && edptr->changed && edptr->filename!="session.py"){
    if (!check_leave(edptr)){
      save_script("lastprg.py",merge_area(edptr->elements));
    }
  }
}

static bool starting; // main1: the session restored at start (the FlowCE start screen)
#ifdef TICE
// The installer's appvars, AppIns00, AppIns01...: INST leaves the first four (255 KB) in the archive
// (Bernard, 2026-10-22: the installer should remove them). Deleted at the start, the OS's way for an
// archived variable (_ChkFindSym, then _DelVarArc, as the toolchain's ti_Delete). Eight names missing
// in a row end the search (a start without them: eight lookups).
extern "C" { volatile unsigned char flowce_var_found __attribute__((used)); } // (set by the assembly below)
static void remove_installer_vars(){
  for (int k=0,miss=0;k<100 && miss<8;++k){
    unsigned char * op1=(unsigned char *)0xD005F8; // (OP1: the type, an appvar, then the name)
    op1[0]=0x15; memcpy(op1+1,"AppIns00",9);
    op1[7]=(unsigned char)('0'+k/10); op1[8]=(unsigned char)('0'+k%10);
    __asm__ volatile("push af\n\tpush bc\n\tpush de\n\tpush hl\n\tpush ix\n\tpush iy\n\t"
                     "ld iy, 0xD00080\n\t"
                     "xor a, a\n\t"
                     "ld (_flowce_var_found), a\n\t"
                     "call 0x02050C\n\t" // _ChkFindSym: hl its entry, de its data; carry: none
                     "jr c, 1f\n\t"
                     "call 0x021434\n\t" // _DelVarArc
                     "ld a, 1\n\t"
                     "ld (_flowce_var_found), a\n"
                     "1:\n\t"
                     "pop iy\n\tpop ix\n\tpop hl\n\tpop de\n\tpop bc\n\tpop af" ::: "memory");
    if (flowce_var_found) miss=0; else ++miss;
  }
}
#endif
int restore_session(const char * fname){
  if (starting){
    starting=false;
    focus_splash(0);
    const string filename(remove_path(remove_extension(fname)));
    focus_hold=true; // the start screen stays until the session is in (no half-drawn console, no status line)
    const bool died=session_guard(true); // (the last start's load ended the app)
    const bool loaded=!died && load_console_state_smem((filename+".xw").c_str());
    session_guard(false);
    const bool aside=!loaded && session_aside();
    focus_status_msg(0); // the loader's "Loading session.xw" or "Evaluating vars" goes (no session: nothing else clears it)
    if (!loaded && !aside){ // first start: tips, any key, the start screen still held
      focus_splash(1);
      int key;
      ck_getkey(&key);
    }
    focus_hold=false;
    focus_invalidate();
    focus_splash_exit(); // (then the console, faded in)
    if (aside)
      focus_status_keep("Kept as sessold");
    return loaded?1:0;
  }
  clear_screen(); // Bdisp_AllClr_VRAM();
  drawRectangle(0,0,LCD_WIDTH_PX,16,COLOR_BLACK);
#ifdef WITH_DESOLVE
  os_draw_string_medium_(0,0,"FlowCE");
#else
  os_draw_string_medium_(0,0,"FlowCE");
#endif
  os_draw_string_medium_(0,C18,"free software, GNU GPL v3");
  // os_draw_string_medium_(0,3*C18,"");
  os_draw_string_medium_(0,4*C18,"Press one of the 5 keys below the screen");
  os_draw_string_medium_(0,5*C18,"will open a fast menu according to the legend");
  os_draw_string_medium_(0,6*C18,"Press sto to save the session");
  const string filename(remove_path(remove_extension(fname)));
  if (load_console_state_smem((filename+".xw").c_str()))
    return 1;
  else {
    statuslinemsg("");
    os_draw_string_medium_(0,9*C18,"Press any key");
    int key; ck_getkey(&key);
    return 0;
  }
}

bool stringtodouble(const string & s1,double & d){
  char * ptr=nullptr;
  d=strtod(s1.c_str(),&ptr);
  return ptr!=nullptr;
}

void do_run(const char * s){
  if ((int)malloc(0xffffff)<45000) // (the free heap: allocator_custom.c)
    focus_layouts_free();
  // ans() (the ANS key) is the last answer, put in parentheses: giac's ans() gave undef (KhiCAS
  // does not record giac's history of answers). A message ("f(x) defined") is no answer.
  char * withans=0; // (plain C: uSTL strings bite)
  if (strstr(s,"ans()")){
    const char * last=""; // (no test on it: v15_flagcheck.py)
    for (int l=Last_Line-1;l>=0;--l)
      if (Line[l].type==LINE_TYPE_OUTPUT){
        last=(const char *)Line[l].str;
        break;
      }
    const int ll=strlen(last),sl=strlen(s);
    int n=0;
    for (const char * p=s;(p=strstr(p,"ans()"));p+=5) ++n;
    if (ll && !strchr(last,' ')){
      oom_soft=1; withans=(char *)malloc(sl+n*(ll+2)+1); oom_soft=0;
    }
    if (withans){
      int k=0;
      for (const char * p=s;*p;){
        if (!strncmp(p,"ans()",5)){
          withans[k++]='(';
          memcpy(withans+k,last,ll);
          k+=ll;
          withans[k++]=')';
          p+=5;
        }
        else
          withans[k++]=*p++;
      }
      withans[k]=0;
      s=withans;
    }
  }
  struct freer { char * p; ~freer(){ free(p); } } withans_freed={withans}; // on every return
  int S=strlen(s);
  const int cap=max(2*S+32,256); // room for the paper-notation pre-pass (* := parentheses)
  oom_soft=1;
  char * buf=(char *)malloc(cap);
  oom_soft=0;
  if (!buf){
    do_confirm("Memory full");
    return;
  }
  buf[S]=0;
  for (int i=0;i<S;++i){
    char c=s[i];
    if (c==0x1e || c==char(0x9c))
      buf[i]='\n';
    else {
      if (c==0x0d)
        buf[i]=' ';
      else
        buf[i]=c;
    }
  }
  answer_prepass(buf,cap,true); // 2sinx -> 2*sin(x), f(x)=... -> f(x):=..., log10 (answer.cc)
  S=strlen(buf);
  if (S==3 && buf[0]=='[' && buf[2]==']' && buf[1]>='A' && buf[1]<='I'){
    string mats=get_timatrix(buf[1]-'A');
    if (mats.size()){
      mats += "=>";
      mats += char((buf[1]-'A')+'a');
      free(buf);
      do_run(mats.c_str());
      return;
    }
  }
  int yn=0; // (no equation of the OS's Y= list written unless asked: Y2 was, at each answer)
  if (S>=5){ // detect "...=>Yk"
    //dbg_printf("detect %s %x %x %x %x\n",buf+S-4,buf[S-4],buf[S-3],buf[S-2],buf[S-1]);
    char c=buf[S-1];
    if (c>='0' && c<='9'){
      char y=buf[S-2];
      if ((y=='y' || y=='Y') && buf[S-3]=='>' && buf[S-4]=='='){
        //buf[S-4]=0;
        yn = (c=='0')?0x19:(c-'1'+0x10);
      }
    }
  }
  giac::ctrl_c=giac::kbd_interrupted=giac::interrupted=false;
  if (1 && xcas_python_eval==0){
    if (!contextptr)
      contextptr=new giac::context;
    focus_phase=80; // evaluation phases, for tools/emu (80 parse ... 89 shown)
    const int defn=simple_definition(buf); // (KhiCAS shows giac's notes on definitions)
    stdostream * savelog=giac::logptr(contextptr);
    if (defn)
      giac::logptr(0,contextptr);
    // Focus: giac's notes ("No checks were made for answer...", "Warning: ...") are not shown;
    // what a program prints is
    if (!strstr(buf,"print"))
      dconsole_mode=0;
    giac::gen g(buf,contextptr);
    focus_phase=90; // (parsed; 91: the graph's check done)
    int graphed=focus_graph_input(buf);
    focus_phase=91;
    if (graphed){ // plot(...): DeltaCE's graph screen (focus_graph.cc)
      dconsole_mode=1;
      if (defn)
        giac::logptr(savelog,contextptr);
      Console_Output(graphed>0?"Graph":graphed==-2?"Can't graph an inequality in x and y":"Can't graph that: one letter, 4 curves at most");
      Console_NewLine(LINE_TYPE_OUTPUT,1);
      free(buf);
      return;
    }
    answer_ctx actx; // the steps around eval are in answer.cc (the host tests run them too)
    focus_busy(1); // "Calculating" after 0.4 s, from giac's checks of the ON key
    giac::control_c_hook=focus_busy_tick;
    answer_before(g,actx,buf,true);
    const char * const note=answer_note(g);
    if (actx.tabled)
      eval_stopped=0;
    else {
      focus_phase=81;
      do_eval(g);
    }
    focus_phase=82;
    std::string msg; // a plain message instead of the result
    giac::gen graw; // g before positive_first
    if (eval_stopped){ // ON, or memory ran out: what the calculation built is freed
      msg=eval_stopped==2?"Out of memory":eval_stopped==3?"Too many recursion levels":"Interrupted";
      g=0;
    }
    else {
      answer_after(g,actx,msg,graw);
      focus_phase=87;
      if (msg.empty() && !giac::interrupted) // ("diverges": g is not shown)
        result_approx(g);
      focus_phase=88;
      if (giac::interrupted || giac::ctrl_c){ // ON while simplifying: giac's "Stopped by user
        msg=oom_hit?"Out of memory":giac::stack_hit?"Too many recursion levels":"Interrupted"; // interruption" texts were in the result
        g=0;
      }
    }
    giac::control_c_hook=0;
    focus_busy(0);
    const char * dv=msg.empty()?answer_diverges(g,actx):0; // a definite integral without a value
    if (dv)
      msg=dv;
    if (oom_hit && msg.empty()){ // memory ran out while simplifying
      msg="Out of memory";
      g=0;
    }
    dconsole_mode=1;
    if (defn){
      giac::logptr(savelog,contextptr);
      if (g.is_symb_of_sommet(giac::at_program)) // the 2D input above shows the function
        msg=std::string(buf,defn)+" defined";
    }
    if (!msg.empty())
      Console_Output(msg.c_str());
    else {
    giac::gen gs;
    int do_logo_graph_eqw=6; // drawn in 2D in the history: no viewer
    xcas::check_do_graph(g,gs,do_logo_graph_eqw,contextptr);
    const bool big=taille(g,256)>=256;
    std::string printed; // (a pointer into the temporary dangled)
    if (!big)
      printed=answer_print(g,graw,actx);
    if (big || printed.size()>=EDIT_LINE_MAX) // (a line of the console holds no more)
      Console_Output("Too long to show");
    else {
      const char * str = printed.c_str();
      set_approx_for(printed);
      Console_Output(str);
      vector<unsigned char> v;
      if (yn)
        tokenize(str,v);
      //dbg_printf("Y2 %s v.size()=%i\n",str,v.size());
      if (v.size()>2){
        char equation_buf[3] = {0x5e, 0, 0};
        equation_buf[1] = yn;
        int res = os_CreateEquation(equation_buf,(equ_t *)&v.front());
        // dbg_printf("create Y2 res=%i\n",res);
      }
    }
    }
    Console_NewLine(LINE_TYPE_OUTPUT,1);
    focus_status_keep(msg.empty()?note:0);
    if (oom_hit)
      giac::ctrl_c=giac::interrupted=false;
    oom_rearm();
    heap_free_probe=(int)malloc(0xffffff); // for tools/emu: free heap after each evaluation
    heap_list_probe=(int)malloc(0xfffffe); // the freed blocks (reusable), and the largest one
    heap_big_probe=(int)malloc(0xfffffd);
  }
  else {
    execution_in_progress_py = 1;
    // set_abort_py();
    int res=micropy_ck_eval(buf);
    execution_in_progress_py = 0;
  }
  free(buf);
  // clear_abort_py();
  if (get_free_memory()<8*1024){
    // FIXME? clear turtle, display msg
  } 
  //Console_Output("Done"); return ;
}

void flowce_angle_from_os(){ giac::angle_radian(os_get_angle_unit(),contextptr); }
void run(const char * s,int do_logo_graph_eqw){
  if (strlen(s)>=2 && (s[0]=='#' ||
		       (s[0]=='/' && (s[1]=='/' || s[1]=='*'))
		       ))
    return;
  do_run(s);
  process_freeze();
  //return ge; 
}

// returns 1 if script was run, 0 otherwise
int run_script(const char* filename) {
  string s;
  if (load_script(filename,s)<=0)
    return 0;
  do_run(s.c_str());
  return 1;
}

void load_khicas_vars(const char * BUF){
  if (!contextptr)
    contextptr=new giac::context;
  dconsole_mode=0;
  xcas_mode(contextptr)=python_compat(contextptr)=0;
  const bool bi=try_parse_i(contextptr);
  try_parse_i(false,contextptr);
  giac::gen g(BUF,contextptr);
  try_parse_i(bi,contextptr);
  statuslinemsg("Evaluating vars",COLOR_RED);
  //       dbg_printf("load_khicas_vars BUF=%s g=%s\n",BUF,g.print().c_str());
  if (g.type==giac::_VECT){
    const giac::vecteur & v =*g._VECTptr;
    for (int i=0;i<v.size();++i){
      const giac::gen & vi=v[i];
      //dbg_printf("load_khicas_vars i=%i v[i]=%s\n",i,vi.print().c_str());
      if (vi.is_symb_of_sommet(giac::at_nodisp) && vi._SYMBptr->feuille.is_symb_of_sommet(giac::at_sto)){
        const giac::gen &f=vi._SYMBptr->feuille._SYMBptr->feuille;
        if (f.type==giac::_VECT && f._VECTptr->size()==2){
          //dbg_printf("load_khicas_vars i=%i\n",i,vi.print().c_str());
          giac::sto(f._VECTptr->front(),f._VECTptr->back(),contextptr);
        }
      }
      else
        giac::eval(vi,1,contextptr);
    }
  }
  else
    g=giac::eval(g,1,contextptr);
  giac::angle_radian(giac::angle_radian(contextptr),giac::context0);
  giac::python_compat(0,contextptr); // the console is math (sessions saved by v1.8 with Python syntax on)
}  

// The C runtime's atexit list (crt0: exit calls it, then gives the calculator back to the OS).
// Emptied before leaving: the destructors of static objects are not needed then, and would run
// after the screen and the stack are given back. (Up to 2.2.3 a record of the list was wiped at
// the start, graphic.c: 2nd quit called 0xFFFFFF and the calculator restarted.)
extern "C" void * _atexit_functions;

void stop(const char * s)
{
  _atexit_functions=0;
  python_free();
#if __clang_major__ >= 19 // CE toolchain v15: GNU as
  asm("ld  sp, (0xD19888)");
#else
  asm("assume	adl = 1\n\t"
    "ld  sp, ($D19888)\n\t"
    : /* output */
    : /* input */
    : /* clobbered registers */
  );
#endif
  lcd_Control = 0b100100101101; // TI-OS default
  exit(1);
}

vector<logo_turtle> & turtle_stack();

extern "C" unsigned char __heapbot[];
extern "C" unsigned char __heaptop[];

int main1(){
  std::vector<giac::gen> ustlv;
  const unsigned * ustlptr=(unsigned *)&ustlv;
  giac::ustl_vecteur_prolog=*ustlptr;
  //dbg_printf("ustlv len=%i %x %x %x %x\n",sizeof(ustlv),ustlptr[0],ustlptr[1],ustlptr[2],ustlptr[3]);
  //dbg_printf("ref_eqwdata=%i ref_complex=%i ref_symbolic=%i ref_vecteur=%i\n",sizeof(giac::ref_eqwdata),sizeof(giac::ref_complex),sizeof(giac::ref_symbolic),sizeof(giac::ref_vecteur));
  //dbg_printf("archive index plus=%i sin=%i\n",giac::archive_function_index(giac::at_plus),giac::archive_function_index(giac::at_sin));
  //dbg_printf("allocfast size refv=%i refs=%i refc=%i\n",sizeof(giac::ref_vecteur),sizeof(giac::ref_symbolic),sizeof(giac::ref_complex));
  if (!contextptr)
    contextptr = new giac::context;
  giac::epsilon(contextptr)=1e-5;

  //do_confirm("SDK init"); return 0;
  // main starts after malloc init
  int i = 0, j = 0;
  
  SetQuitHandler(save_session); // automatically save session when exiting
  // FIXME turtle
  turtle(); 
  turtle_stack(); // required to init turtle
  Console_Init();
  // FlowCE runs on every OS version (KhiCAS refused OS 5.8.2 and later on the TI-84 Plus CE)
  // do_confirm("console init");
  focus_init(); // the palette, for the start screen
  starting=true;
  restore_session("session");
  answer_simplify(); // the restored setting, for the status bar
  angle_radian(os_get_angle_unit(),contextptr);
	
  //dbg_printf("main1\n");
  //dbg_printf("plus %x %x\n",(size_t)giac::at_plus->ptr(),(size_t) giac::_plus);
  //pythonjs_static_heap=(char *)malloc(pythonjs_heap_size);
  python_init(pythonjs_stack_size,pythonjs_heap_size);
  //dbg_printf("main2\n");
  //do_confirm("after init");
  //load_config();
  //{int K; ck_getkey(&K); sdk_end(); return 0;}
  focus_init();
  Console_Disp(1);
  init_locale();
  // { statuslinemsg("after console init"); int key; GetKey(&key); }
  //do_confirm("ready");
  //Bkey_SetAllFlags(0x80); // disable catalog syscall 0x0EA1 on the Prizm
  // initialize failed ?
  // if (!(line && free_stack && mem && stack && symtab && binding && arglist && logbuf))		return 0;
  while (1) { 
    //dbg_printf("main1 loop\n");
    const Char *expr;
    if ( (expr=Console_GetLine())== nullptr)
      stop("memory error");
    else if (strcmp(expr,"kill")==0
        // && confirm("Quitter?","F1: confirm,  F5: cancel")==KEY_CTRL_F1
        ){
      save("session"); // FIXME TICE
      if (strcmp(session_filename,"session")) // save without confirmation
        save(session_filename);
      break;
    }
    else if (strcmp(expr,"restart")==0){
      if (confirm("Clear variables?","F1: cancel,  F5: confirm")!=KEY_CTRL_F5){
        Console_Output(" cancelled");
        Console_NewLine(LINE_TYPE_OUTPUT,1);
        //ck_getkey(&key);
        Console_Disp(1);
        continue;
      }
      run("restart");
    }
    // should save in another file
    else if (strcmp(expr,"=>")==0 || strcmp(expr,"=>\n")==0){
      save_session();
      Console_Output((Char*)"Session saved");
    }
    else {
      save_console_state_smem("session.xw"); 
      run(expr);
      focus_evaluated();
    }
    //print_mem_info();
    Console_NewLine(LINE_TYPE_OUTPUT,1);
    //ck_getkey(&key);
    Console_Disp(1);
  }
  return 1;
}

// uintptr_t stack_ptr=0;

int main(){
  uintptr_t appstart=(0x3b0000-3);
  appstart -= *(uintptr_t *) appstart;
  uintptr_t pcmain = (uintptr_t) main;
  dbg_printf("appstart=%p pcmain=%p\n",appstart,pcmain);
  if (pcmain<appstart || pcmain>=0x3b0000)
    return 1;
#ifdef TICE
  remove_installer_vars(); // (on the OS's stack, before the app's: the OS writes the flash)
#endif
  stack_reserve();
#if __clang_major__ >= 19 // CE toolchain v15: GNU as
  asm volatile("ld  (0xD19888), sp\n\t"
               "ld  sp, (_flowce_stack_top)" ::: "memory");
#else
  asm("assume	adl = 1\n\t"
      "ld  ($D19888), sp\n\t"
      "ld  sp, (_flowce_stack_top)\n\t"
      :        /* output */
      :  /* input */
      : /* clobbered registers */
    );
#endif
  sdk_init();
  mp_stack_ctrl_init();
#ifdef WITH_LCDMALLOC
  giac::tab11=(giac::char11*) malloc(giac::ALLOC11*sizeof(giac::char11));
  giac::tab16=(giac::char16*) malloc(giac::ALLOC16*sizeof(giac::char16));
  giac::tab15=(giac::char15*) malloc(giac::ALLOC15*sizeof(giac::char15));
  giac::tab36=(giac::char36*) malloc(giac::ALLOC36*sizeof(giac::char36));
#else
#ifdef WITH_LCDMALLOC  // should never be reached
  giac::tab11=(giac::char11*) (((unsigned char *) __heapbot);
#else
  giac::tab11=(giac::char11*) (((unsigned char *) lcd_Ram)+LCD_WIDTH_PX*LCD_HEIGHT_PX);
#endif
  giac::tab16=(giac::char16*)(giac::tab11+giac::ALLOC11);
  giac::tab15=(giac::char15*)(giac::tab16+giac::ALLOC16);
  giac::tab36=(giac::char36*)(giac::tab15+giac::ALLOC15);
#endif // WITH_LCDMALLOC
  oom_rearm();
  stack_floor();
  main1();
  _atexit_functions=0; // (stop)
  python_free();
  sdk_end();
#if __clang_major__ >= 19 // CE toolchain v15: GNU as
  asm("ld  sp, (0xD19888)");
#else
  asm("assume	adl = 1\n\t"
      "ld  sp, ($D19888)\n\t"
      :        /* output */
      :  /* input */
      : /* clobbered registers */
    );
#endif
  return 0;
}

int do_confirm(const char * s){
  return confirm(s,("F1: yes,     F5: cancel"))==KEY_CTRL_F1;
}

