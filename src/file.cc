#include <cmath>
#include <string>

#include "k_csdk.h"
#include "textGUI.h"
#include "console.h"
#include "focus.h"
#include "ui_gfx.h"
#include "ui_font.h"
#include "ui_fontdata.h"
#include "main.h"
#include <ti/vars.h>
#include <cstring>
using namespace std;
extern "C" { extern volatile char oom_soft; } // allocator_custom.c: malloc returns 0 when memory is short
constexpr const int xwaspy_shift=33; // must be between 32 and 63, reflect in xcas.js and History.cc

string filename_script(const char * filename){
  string f(remove_extension(filename));
  if (f.size()>7)
    f=f.substr(0,7);
  return f + "_.py"; // _ to end var name
}  

bool save_script(const char * filename,const string & s){
  return write_file(filename_script(filename).c_str(),s.c_str());
}

int load_script(const char * filename,std::string & s){
  const char * ptr=read_file(filename_script(filename).c_str());
  //dbg_printf("load %x %s\n",ptr,(ptr?ptr:""));
  if (!ptr){
    ptr=read_file(filename);
    if (!ptr)
      return 0;
  }
  //dbg_printf("load %x %x %x %x\n",ptr[0],ptr[1],ptr[2],ptr[3]);
  s=ptr;
  return 1;
}

size_t Bfile_ReadFile_OS4(const char * & hf_){
  const unsigned char * hf=(const unsigned char *)hf_;
  const size_t n=(((((hf[0]<<8)+hf[1])<<8)+hf[2])<<8)+hf[3];
  hf_ += 4;
  return n;
}

size_t Bfile_ReadFile_OS2(const char * & hf_){
  const unsigned char * hf=(const unsigned char *)hf_;
  const size_t n=(hf[0]<<8)+hf[1];
  hf_ += 2;
  return n;
}

void Bfile_ReadFile_OS(const char * &hf,char * dest,size_t len){
  memcpy(dest,hf,len);
  hf += len;
}

// the blocks of a saved session follow one another from hf and end by e (a damaged file's lengths went anywhere)
static bool session_sound(const char * hf,const char * e){
  for (int i=0;i<2;++i){ // the variables, the script
    if (e-hf<4) return false;
    const size_t n=Bfile_ReadFile_OS4(hf);
    if (n>size_t(e-hf)) return false;
    hf+=n;
  }
  for (;;){ // the lines
    if (e-hf<2) return false;
    const size_t l=Bfile_ReadFile_OS2(hf);
    if (!l) return true;
    if (l+4>size_t(e-hf)) return false;
    hf+=l+4;
  }
}

#define Current_Line (Start_Line + Cursor.y)
bool load_console_state_smem(const char * filename){
  char statbuf[32];
  strcpy(statbuf,"Loading ");
  strcat(statbuf,filename);  
  statuslinemsg(statbuf,COLOR_RED);
  //dbg_printf("load_console_state %s\n",filename);
  const char * hf=read_file(filename);
  //if (!hf){ console_output(filename,strlen(filename)); console_output(" not found\n",11); return true; }
  // if (strcmp(filename,"session.xw")){ console_output(hf,8); return true; }
  if (!hf) return false;
  const char * end=hf+read_file_size;
  string str;
  if (strncmp(hf,"#xwaspy\n",8)==0){
    hf+=8;
    const char * source=hf;
    for (;*source;source+=4){
      while (*source=='\n' || *source==' ' || (*source>='a' && *source<='~')){
        char c=*source;
        if (c=='}')
          c=')';
        if (c=='|')
          c=';';
        if (c=='~')
          c=':';
        str += c;
        ++source;
      }
      if (!*source)
        break;
      const unsigned char a=source[0]-xwaspy_shift,b=source[1]-xwaspy_shift,c=source[2]-xwaspy_shift,d=source[3]-xwaspy_shift;
      str += char((a<<2)|(b>>4));
      str += char((b<<4)|(c>>2));
      str += char((c<<6)|d);
    }
    hf=str.c_str();
    end=hf+str.size();
  }
  if (!session_sound(hf,end)) return false;
  size_t L=Bfile_ReadFile_OS4(hf);
  oom_soft=1; // (0 rather than the end of the app)
  char * BUF=L<60000?(char *)malloc(L+4):0;
  oom_soft=0;
  if (!BUF)
    return false;
  BUF[1]=BUF[0]='/'; // avoid trying python compat.
  BUF[2]='\n';
  Bfile_ReadFile_OS(hf,BUF+3,L);
  BUF[L+3]=0;
  for (char * p=BUF;;){ // one variable at a time: two lists of 115 numbers parsed at once ran out of memory
    char * q=strstr(p+3,"\t\t");
    if (q)
      *q=0;
    load_khicas_vars(p);
    if (!q)
      break;
    p=q-1;
    memcpy(p,"//\n",3);
  }
  free(BUF);
  dconsole_mode=1;
  // read script
  L=Bfile_ReadFile_OS4(hf);
  //dbg_printf("read script size=%i\n",L);
  if (L>8000) // (not on the stack; this app has no editor for it)
    hf+=L;
  else if (L>0){
    char bufscript[L+1];
    Bfile_ReadFile_OS(hf,bufscript,L);
    bufscript[L]=0;
    if (edptr==nullptr)
      edptr=new textArea;
    if (edptr){
      edptr->elements.clear();
      edptr->clipline=-1;
      edptr->filename=remove_path(remove_extension(filename))+".py";
      //cout << "script " << edptr->filename << endl;
      edptr->editable=true;
      edptr->changed=false;
      edptr->python=FLOWCE_PYTHON; // the build's program syntax (a build with units has no Python)
      edptr->elements.clear();
      edptr->y=0;
      add(edptr,bufscript);
      edptr->line=0;
      //edptr->line=edptr->elements.size()-1;
      edptr->pos=0;
    }    
  }
  // read console state
  // insure parse messages are cleared
  Console_Init();
  Console_Clear_EditLine();
  for (;;){
    unsigned short int l = Bfile_ReadFile_OS2(hf);
    //dbg_printf("read level size=%i\n",l);
    if ( l==0){
      break;
    }
    unsigned short int curs = Bfile_ReadFile_OS2(hf);
    unsigned char type = *hf; ++hf;
    unsigned char readonly = *hf; ++hf;
    if (l>=4000){ // (longer than the edit line, which it goes through)
      hf+=l;
      continue;
    }
    char buf[l+1];
    Bfile_ReadFile_OS(hf,buf,l);
    buf[l]=0;
    //dbg_printf("read level size=%i %s\n",l,buf);
    // ok line ready in buf
    while (Line[Current_Line].readonly)
      Console_MoveCursor(CURSOR_DOWN);
    Console_Input(buf);
    Console_NewLine(LINE_TYPE_INPUT, 1);
    if (Current_Line>0){
      line & cur=Line[Current_Line-1];
      cur.type=type>LINE_TYPE_CONT?LINE_TYPE_INPUT:type;
      cur.readonly=readonly;
      cur.start_col+=curs>l?0:curs;
    }
  }
  //dbg_printf("console loaded\n");
  console_changed=0;
  focus_invalidate();
  Console_FMenu_Init(); // insure the menus are sync-ed
  return true;
}

void Bfile_WriteFile_OS(char * & buf,const void * ptr,size_t len){
  memcpy(buf,ptr,len);
  buf += len;
}
void Bfile_WriteFile_OS4(char * & buf,size_t n){
  buf[0]= 0; // n>>24;
  buf[1]= (n>>16) & 0xff;
  buf[2]= (n & 0xffff)>>8;
  buf[3]= n & 0xff;
  buf += 4;
}
void Bfile_WriteFile_OS2(char * & buf,unsigned short n){
  buf[0]= n>>8;
  buf[1]= n & 0xff;
  buf += 2;
}

namespace giac { extern size_t stack_floor; } // (kglobal.cc)
static void save_failed(const char * why="Not saved: memory full"){
  console_changed=1;
  focus_status_keep(why);
}
void save_console_state_smem(const char * filename,bool xwaspy){
  console_changed=0;
  //dbg_printf("save_console_state %s\n",filename);
  int skipped=0; // (variables too large for the memory left)
  struct freer { char * p; ~freer(){ free(p); } } state={khicas_state(skipped)};
  if (!state.p)
    return save_failed();
  const int statesize=strlen(state.p);
  //dbg_printf("save_console_state %s %i\n",filename,statesize);
  string script;
  if (edptr)
    script=merge_area(edptr->elements);
  const int scriptsize=script.size();
  // save format: line_size (2), start_col(2), line_type (1), readonly (1), line
  int size=2*sizeof(int)+statesize+scriptsize;
  int start_row=0;//Last_Line-max_lines_saved; 
  if (start_row<0) start_row=0;
  for (int i=start_row;i<=Last_Line;++i){
    size += 2*sizeof(short)+2*sizeof(char)+strlen((const char *)Line[i].str);
  }
  if ((size_t)&size<giac::stack_floor+size) // (the buffer is on the stack)
    return save_failed();
  char savebuf[size+4];
  char * hFile=savebuf;
  // save variables and modes
  Bfile_WriteFile_OS4(hFile, statesize);
  Bfile_WriteFile_OS(hFile, state.p, statesize);
  // save script
  Bfile_WriteFile_OS4(hFile, scriptsize);
  Bfile_WriteFile_OS(hFile, script.c_str(), scriptsize);
  // save console state
  // save console state
  for (int i=start_row;i<=Last_Line;++i){
    const line & cur=Line[i];
    const unsigned short l=strlen((const char *)cur.str);
    Bfile_WriteFile_OS2(hFile, l);
    const unsigned short s=cur.start_col;
    Bfile_WriteFile_OS2(hFile, s);
    unsigned char c=cur.type;
    Bfile_WriteFile_OS(hFile, &c, sizeof(c));
    c=1;//cur.readonly;
    Bfile_WriteFile_OS(hFile, &c, sizeof(c));
    unsigned char buf[l+1];
    buf[l]=0;
    strcpy((char *)buf,(const char*)cur.str); 
    unsigned char *ptr=buf,*strend=ptr+l;
    for (;ptr<strend;++ptr){
      if (*ptr==0x9c)
        *ptr='\n';
    }
    Bfile_WriteFile_OS(hFile, buf, l);
  }
  constexpr const char BUF[2]={0,0};
  // char BUF[3]={0,0,0}; // might be more secure...
  Bfile_WriteFile_OS(hFile, BUF, sizeof(BUF));
  int len=hFile-savebuf;
  //dbg_printf("save_session xwaspy=%i len=%i data=%x %x %x %x %x %x %x %x\n",xwaspy,len,savebuf[0]& 0xff,savebuf[1]& 0xff,savebuf[2]& 0xff,savebuf[3]& 0xff,savebuf[4]& 0xff,savebuf[5]& 0xff,savebuf[6]& 0xff,savebuf[7]& 0xff);
  if (
      0
      ){
    // save as an ascii file beginning with #xwaspy
    char * buf=savebuf;
    int newlen=4*(len+2)/3+10;
    char newbuf[newlen];
    strcpy(newbuf,"#xwaspy\n");
    hFile=newbuf+8;
    for (int i=0;i<len;i+=3,hFile+=4){
      // keep space \n and a..z chars
      char c;
      while (i<len && ((c=buf[i])==' ' || c=='\n' || c=='{' || c==')' || c==';' || c==':' || c=='\n' || (c>='a' && c<='z')) ){
        if (c==')')
          c='}';
        if (c==':')
          c='~';
        if (c==';')
          c='|';
        *hFile=c;
        ++hFile;
        ++i;
      }
      unsigned char a=buf[i],b=i+1<len?buf[i+1]:0,C=i+2<len?buf[i+2]:0;
      hFile[0]=xwaspy_shift+(a>>2);
      hFile[1]=xwaspy_shift+(((a&3)<<4)|(b>>4));
      hFile[2]=xwaspy_shift+(((b&0xf)<<2)|(C>>6));
      hFile[3]=xwaspy_shift+(C&0x3f);
    }
    //dbg_printf("save_session XWASPY %s\n",newbuf);
    //*hFile=0; ++hFile; 
    //*hFile=0; ++hFile;
    write_file(filename,newbuf,hFile-newbuf);
  }
  else {
    if (!write_file(filename,savebuf,len)){
      string var(remove_extension(filename)); // (as write_file: 8 letters)
      if (var.size()>8)
        var=var.substr(0,8);
      return file_exists(var.c_str())==2?save_failed("Not saved: archived"):save_failed();
    }
    if (skipped)
      focus_status_keep("Large variable not saved");
  }
}

int get_filename(char * filename,const char * extension,const char * title){
  lock_alpha();
  if (extension){
    const int l=strlen(extension);
    if (l && extension[l-1]=='y')
      handle_f5();
  }
  string str;
  const int res=inputline(title?title:"Save as","Name:",str,false);
  reset_kbd(); // (lock_alpha)
  if (res==KEY_CTRL_EXIT || str.empty())
    return 0;
  if (extension && *extension){
    const size_t ext_len=strlen(extension);
    if (str.size()<ext_len || memcmp(str.c_str()+str.size()-ext_len,extension,ext_len))
      str += extension;
  }
  if (str.size()>MAX_FILENAME_SIZE){
    focus_status_keep("Filename too long");
    return 0;
  }
  strcpy(filename,str.c_str());
  // if file already exists, warn, otherwise create
  string var(remove_extension(filename)); // (the variable's name: no extension, 8 letters)
  if (var.size()>8)
    var=var.substr(0,8);
  if (!file_exists(var.c_str()))
    return 1;
  if (confirm("  File exists!",
              "F1: overwrite, F5: cancel"
              )==KEY_CTRL_F1)
    return 1;
  return 0;
}

// read equation or matrix from 83 OS to a string
// token list https://github.com/adriweb/tivars_lib_cpp/blob/master/programs_tokens.csv
string detokenize(const unsigned char * ptr,int len){
  //dbg_printf("detokenize ptr=%x len=%i\n",(unsigned)ptr,len);
  string res;
  if (len<=0)
    return res;
  const unsigned char * ptrend=ptr+len;
  char buf[32];
  for (;ptr<ptrend;++ptr,res+=buf){
    unsigned char c=*ptr;
    //dbg_printf("detokenize loop ptr=%x char c=%x\n",(unsigned)ptr,c);
    buf[0]=buf[1]=buf[2]=buf[3]=buf[4]=buf[5]=0; // prepare for *buf=character
    switch (c){
    case 0x6:
      *buf='[';
      continue;
    case 0x7:
      *buf=']';
      continue;
    case 0x8:
      *buf='{';
      continue;
    case 0x9:
      *buf='}';
      continue;
    case 0xc:
      //strcpy(buf,"^-1");
      buf[0]='^'; buf[1]='-'; buf[2]='1';
      continue;
    case 0xd:
      buf[0]='^'; buf[1]='2'; 
      // strcpy(buf,"^2");
      continue;
    case 0xe:
      buf[0]='^'; buf[1]='*'; 
      // strcpy(buf,"^*");
      continue;
    case 0xf:
      buf[0]='^'; buf[1]='3'; 
      // strcpy(buf,"^3");
      continue;
    case 0x10:
      *buf='(';
      continue;
    case 0x11:
      *buf=')';
      continue;
    case 0x24:
      strcpy(buf,"integrate(");
      continue;
    case 0x2a:
      *buf='"';
      continue;
    case 0x2b:
      *buf=',';
      continue;
    case 0x2c:
      *buf='i';
      continue;
    case 0x2d:
      *buf='!';
      continue;
    case 0x3a:
      *buf='.';
      continue;
      /*
    case 0x3b:
      strcpy(buf," or ");
      continue;
    case 0x3c:
      strcpy(buf," xor ");
      continue;
    case 0x40:
      strcpy(buf," and ");
      continue;
    case 0xb8:
      strcpy(buf,"not(");
      continue;
      */
    case 0x3e:
      *buf=':';
      continue;
    case 0x5e: // Yj?
      ++ptr;
      if (c==0x19)
        c=0xf;
      if (c>=0xf && c<=0x18){
        buf[0]='y';
        buf[1]='0'+(c-0xf);
        continue;
      }
      return "";
    case 0x6a:
      buf[0]='=';
      continue;
    case 0x6b:
      *buf='<';
      continue;
    case 0x6c:
      *buf='>';
      continue;
    case 0x6d:
      buf[0]='<'; buf[1]='='; // strcpy(buf,"<=");
      continue;
    case 0x6e:
      buf[0]='>'; buf[1]='='; // strcpy(buf,">=");
      continue;
    case 0x6f:
      buf[0]='!'; buf[1]='='; // strcpy(buf,"!=");
      continue;
    case 0x70:
      *buf='+';
      continue;
    case 0x71: case 0xb0:
      *buf='-';
      continue;
    case 0x82:
      *buf='*';
      continue;
    case 0x83:
      *buf='/';
      continue;
    case 0xf0:
      *buf='^';
      continue;
    case 0xac:
      buf[0]='p'; buf[1]='i'; // strcpy(buf,"pi");
      continue;
    case 0xb2:
      buf[0]='a'; buf[1]='b'; buf[2]='s'; buf[3]='('; // strcpy(buf,"abs(");
      continue;
    case 0xb3:
      buf[0]='d'; buf[1]='e'; buf[2]='t'; buf[3]='('; // strcpy(buf,"det(");
      continue;
    case 0xb4:
      buf[0]='i'; buf[1]='d'; buf[2]='n'; buf[3]='('; // strcpy(buf,"idn(");
      continue;
    case 0xb5:
      buf[0]='d'; buf[1]='i'; buf[2]='m'; buf[3]='('; // strcpy(buf,"dim(");
      continue;
    case 0xb6:
      buf[0]='s'; buf[1]='u'; buf[2]='m'; buf[3]='('; // strcpy(buf,"sum(");
      continue;
    case 0xb7:
      strcpy(buf,"product(");
      continue;
    case 0xb9:
      buf[0]='i'; buf[1]='n'; buf[2]='t'; buf[3]='('; // strcpy(buf,"int(");
      continue;
    case 0xba:
      buf[0]='f'; buf[1]='r'; buf[2]='a'; buf[3]='c';buf[4]='('; // strcpy(buf,"frac(");
      continue;
    case 0xbb:
      ++ptr; c=*ptr;
      if (c==8){
        buf[0]='l'; buf[1]='c'; buf[2]='m'; buf[3]='('; // strcpy(buf,"lcm(");
      } else if (c==9){
        buf[0]='g'; buf[1]='c'; buf[2]='d'; buf[3]='(';//strcpy(buf,"gcd(");
      } else if (c==0x25){
        buf[0]='c'; buf[1]='o'; buf[2]='n'; buf[3]='j';buf[4]='('; // strcpy(buf,"conj(");
      } else if (c==0x26){
        buf[0]='r'; buf[1]='e'; buf[2]='(';//strcpy(buf,"re(");
      } else if (c==0x27){
        buf[0]='i'; buf[1]='m'; buf[2]='(';  // strcpy(buf,"im(");
      } else if (c==0x2d){
        buf[0]='r'; buf[1]='e'; buf[2]='f'; buf[3]='('; // strcpy(buf,"ref(");
        //strcpy(buf,"ref(");
      } else if (c==0x2e){
        buf[0]='r'; buf[1]='r'; buf[2]='e'; buf[3]='f';buf[4]='('; // strcpy(buf,"rref(");
      } else return "";
      continue;
    case 0xbc:
      buf[0]='s'; buf[1]='q'; buf[2]='r'; buf[3]='t';buf[4]='('; // strcpy(buf,"frac(");
      continue;
    case 0xbe:
      buf[0]='l'; buf[1]='n'; buf[2]='(';  // strcpy(buf,"ln(");
      continue;
    case 0xbf:
      buf[0]='e'; buf[1]='x'; buf[2]='p'; buf[3]='('; // strcpy(buf,"exp(");
      continue;
    case 0xc0:
      strcpy(buf,"log10(");
      continue;
    case 0xc1:
      strcpy(buf,"alog10(");
      continue;
    case 0xc2:
      buf[0]='s'; buf[1]='i'; buf[2]='n'; buf[3]='('; // strcpy(buf,"sin(");
      continue;
    case 0xc3:
      buf[0]='a'; buf[1]='s'; buf[2]='i'; buf[3]='n'; buf[4]='('; // strcpy(buf,"asin(");
      continue;
    case 0xc4:
      buf[0]='c'; buf[1]='o'; buf[2]='s'; buf[3]='('; // strcpy(buf,"cos(");
      continue;
    case 0xc5:
      buf[0]='a'; buf[1]='c'; buf[2]='o'; buf[3]='s'; buf[4]='('; // strcpy(buf,"acos(");
      continue;
    case 0xc6:
      buf[0]='t'; buf[1]='a'; buf[2]='n'; buf[3]='('; // strcpy(buf,"tan(");
      continue;
    case 0xc7:
      buf[0]='a'; buf[1]='t'; buf[2]='a'; buf[3]='n'; buf[4]='('; // strcpy(buf,"atan(");
      continue;
    case 0xc8:
      buf[0]='s'; buf[1]='i'; buf[2]='n'; buf[3]='h'; buf[4]='('; // strcpy(buf,"sinh(");
      continue;
    case 0xc9:
      strcpy(buf,"asinh(");
      continue;
    case 0xca:
      buf[0]='c'; buf[1]='o'; buf[2]='s'; buf[3]='h'; buf[4]='('; // strcpy(buf,"cosh(");
      continue;
    case 0xcb:
      strcpy(buf,"acosh(");
      continue;
    case 0xcc:
      buf[0]='t'; buf[1]='a'; buf[2]='n'; buf[3]='h'; buf[4]='('; // strcpy(buf,"tanh(");
      continue;
    case 0xcd:
      strcpy(buf,"atanh(");
      continue;
    case 0xef:
      ++ptr;
      c=*ptr;
      if (c==0x2e){
        *buf='/';
        continue;
      }
      if (c==0x33){
        buf[0]='s'; buf[1]='u'; buf[2]='m'; buf[3]='('; // strcpy(buf,"sum(");
        continue;
      }
    default:
      if (c>=0x41 && c<=0x5a){
        *buf=c+0x20;
        continue;
      }
      if (c>=0x30 && c<=0x39){
        *buf=c;
        continue;
      }
      return ""; // unrecognized
    }
  }
  return res;
}

string get_tivar(const char * varname){
  if (!varname)
    return "";
  const unsigned char * ptr=nullptr;
  int len=0;
  if (varname[0]=='['){
    // matrix
  } else {
    const equ_t * eqptr=os_GetEquationData(varname,nullptr);
    //dbg_printf("get_tivar varname[0]=%x [1]=%x [2]=%x ptr=%x\n",varname[0],varname[1],varname[2],(unsigned) eqptr);
    if (!eqptr)
      return "";
    ptr=(unsigned char *)eqptr->data;
    len=eqptr->len;
  }
  return detokenize(ptr,len);
}

inline bool isalpha_(char c){
  return (c>='A' && c<='Z') || (c>='a' && c<='z') || (c>='0' && c<='9') || c=='_';
}
inline bool isnum(char c){
  return c>='0' && c<='9';
}

// source==s, target=t, returns size
int in_tokenize(const char * s,unsigned char * t){
  unsigned char * t0=t;
  bool instring=false,maybeneg=true,nextmaybeneg;
  for (;*s;maybeneg=nextmaybeneg){
    char c=*s;
    nextmaybeneg=false;
    if (c=='"'){
      instring = !instring;
      *t=0x2a; ++t; ++s;
      continue;
    }
    switch (c){
    case ',':
      nextmaybeneg=true;
      *t=0x2b; ++t; ++s;
      continue;
    case '.':
      *t=0x3a; ++t; ++s;
      continue;
    case '+':
      *t=0x70; ++t; ++s;
      continue;
    case '-':
      *t=maybeneg?0xb0:0x71; ++t; ++s;
      continue;
    case '*':
      *t=0x82; ++t; ++s;
      continue;
    case '/':
      nextmaybeneg=true;
      //*t=0x83; ++t; ++s;
      *t=0xef; t[1]=0x2e; t+=2; ++s;
      continue;
    case '^':
      nextmaybeneg=true;
      if (s[1]=='2'){
        *t=0xd; ++s;
      }
      else if (s[1]=='*'){
        *t=0xe; ++s;
      }
      else if (s[1]=='3'){
        *t=0xf; ++s;
      }
      else if (s[1]=='-' && s[2]=='1'){
        *t=0xc; s+=2;
      }
      else
        *t=0xf0;
      ++t; ++s;
      continue;
    case '=':
      nextmaybeneg=true;
      *t=0x6a; ++t; ++s;
      continue;
    case ':':
      nextmaybeneg=true;
      *t=0x3e; ++t; ++s;
      continue;
    case '[':
      nextmaybeneg=true;
      *t=0x6; ++t; ++s;
      continue;
    case ']':
      *t=0x7; ++t; ++s;
      continue;
    case '{':
      nextmaybeneg=true;
      *t=0x8; ++t; ++s;
      continue;
    case '}':
      *t=0x9; ++t; ++s;
      continue;
    case '>':
      nextmaybeneg=true;
      if (s[1]=='='){
        *t=0x6e; ++s;
      } else 
        *t=0x6c; 
      ++t; ++s;
      continue;
    case '<':
      nextmaybeneg=true;
      if (s[1]=='='){
        *t=0x6d; ++s;
      } else 
        *t=0x6b; 
      ++t; ++s;
      continue;
    case '!':
      if (s[1]=='='){
        *t=0x6f; ++s;
      } else 
        *t=0x2d; 
      ++t; ++s;
      continue;
    case '(':
      *t=0x10; ++t; ++s;
      nextmaybeneg=true;
      continue;
    case ')':
      *t=0x11; ++t; ++s;
      continue;
    }
    if (instring || isnum(c)){
      *t=c;
      ++t; ++s;
      continue;
    }
    const char * ptr=s;
    for (;*ptr;++ptr){
      if (!isalpha_(*ptr))
        break;
    }
    // we have a word between s and ptr, *s included, *ptr not
    int l=ptr-s;
    //dbg_printf("tokenize s=%s ptr=%s l=%i\n",s,ptr,l);
    if (l==0) return 0; // not recognized
    if (l==1){
      if (c=='i')
        *t=0x2c;
      else {
        if (c>='a' && c<='z') // capitalize single char
          *t=c-'a'+'A';
        else
          *t=c;
      }
      ++t; ++s; continue;
    }
    if (l==2){
      if (c=='p' && s[1]=='i'){
        *t=0xac;
        ++t; s+=2; continue;
      }
      else if ((c=='y' || c=='Y') && isnum(s[1])){
        *t=0x5e;
        c=s[1]-'0';
        if (c==0) c+=10;
        t[1]=c-1+0x10;
        t+=2; s+=2; continue;
      }
    }
    if (*ptr!='('){
      // copy unchanged
      memcpy(t,s,l);
      t+=l; s+=l;
      continue;
    }
    const char *s1=s;
    s=ptr+1; // skip open(
    bool invert=false,hyper=false;
    if (l==4){
      if (c=='a'){
        invert=true;
        ++s1; --l;
      }
      else if (s[3]=='h'){
        hyper=true;
        --l;
      }
    }
    if (l==5 && c=='a' && s[4]=='h'){
      hyper=true;
      ++s1; --l;
    }
    //dbg_printf("tokenize1 rems=%s s1=%s l=%i invert-%i hyper=%i\n",s,s1,l,invert,hyper);
    if (l==3){
      if (s1[0]=='e' && s1[1]=='x' && s1[2]=='p' && !hyper && !invert){
        nextmaybeneg=true;
        *t=0xbf;
        ++t;
        continue;
      }
      if (s1[0]=='l' && s1[1]=='o' && s1[2]=='g' && !hyper && !invert){
        nextmaybeneg=true;
        *t=0xbe;
        ++t;
        continue;
      }
      if (s1[0]=='a' && s1[1]=='b' && s1[2]=='s' && !hyper && !invert){
        nextmaybeneg=true;
        *t=0xb2;
        ++t;
        continue;
      }
      if (s1[0]=='s' && s1[1]=='i' && s1[2]=='n'){
        nextmaybeneg=true;
        *t=hyper?(invert?0xc9:0xc8):(invert?0xc3:0xc2);
        ++t;
        continue;
      }
      if (s1[0]=='c' && s1[1]=='o' && s1[2]=='s'){
        nextmaybeneg=true;
        *t=hyper?(invert?0xcb:0xca):(invert?0xc5:0xc4);
        ++t;
        continue;
      }
      if (s1[0]=='t' && s1[1]=='a' && s1[2]=='n'){
        nextmaybeneg=true;
        *t=hyper?(invert?0xcd:0xcc):(invert?0xc7:0xc6);
        ++t;
        continue;
      }
      if (s1[0]=='s' && s1[1]=='u' && s1[2]=='m'){
        nextmaybeneg=true;
        *t=0xb6;
      }
      else if (s1[0]=='g' && s1[1]=='c' && s1[2]=='d'){
        nextmaybeneg=true;
        *t=0xbb; ++t; *t=9;
      }
      else if (s1[0]=='l' && s1[1]=='c' && s1[2]=='m'){
        nextmaybeneg=true;
        *t=0xbb; ++t; *t=8;
      }
      else if (s1[0]=='d' && s1[1]=='e' && s1[2]=='t'){
        nextmaybeneg=true;
        *t=0xb3;
      }
      else if (s1[0]=='i' && s1[1]=='d' && s1[2]=='n'){
        nextmaybeneg=true;
        *t=0xb4;
      }
      else if (s1[0]=='d' && s1[1]=='i' && s1[2]=='m'){
        nextmaybeneg=true;
        *t=0xb5;
      }
      else if (s1[0]=='i' && s1[1]=='n' && s1[2]=='t'){
        nextmaybeneg=true;
        *t=0xb9;
      }
      else return 0; // not recognized
      ++t; continue;
    } // l==3
    if (l==2){
      if (s1[0]=='l' && s1[1]=='n'){
        nextmaybeneg=true;
        *t=0xbe;
      }
      else if (s1[0]=='r' && s1[1]=='e'){
        nextmaybeneg=true;
        *t=0xbb; ++t; *t=0x26;
      }
      else if (s1[0]=='i' && s1[1]=='m'){
        nextmaybeneg=true;
        *t=0xbb; ++t; *t=0x27;
      }
      else return 0;
      ++t;
      continue;
    }
    if (l==4){
      if (strncmp(s1,"sqrt",4)==0){
        nextmaybeneg=true;
        //dbg_printf("tokenize sqrt\n");
        *t=0xbc;
      }
      else if (strncmp(s1,"conj",4)==0){
        nextmaybeneg=true;
        *t=0xbb; ++t; *t=0x25;
      }
      else return 0;
      ++t;
      continue;
    }
    if (l==5 && strncmp(s1,"log10",5)==0){
      nextmaybeneg=true;
      *t=0xc0;
      ++t;
      continue;
    }
    if (l==6 && strncmp(s1,"alog10",6)==0){
      nextmaybeneg=true;
      *t=0xc1;
      ++t;
      continue;
    }
    if (l==7 && strncmp(s1,"product",7)==0){
      nextmaybeneg=true;
      *t=0xb7;
      ++t;
      continue;
    }
    if (l==9 && strncmp(s1,"integrate",9)==0){
      nextmaybeneg=true;
      *t=0x24;
      ++t;
      continue;
    }
  } // end while (*s)
  return t-t0;
}

void tokenize(const char * s,vector<unsigned char> & v){
  v.clear();
  const int l=strlen(s);
  if (l>4096)
    return;
  int extra=0;
  for (const char * ptr=s;*ptr;++ptr){
    if (*ptr=='/')
      ++extra;
  }
  if (l+extra>0xffff)
    return;
  unsigned char buf[2+l+extra]; // header + room for / translated to 2 bytes
  unsigned char * ptr=buf+2;
  const int tsize=in_tokenize(s,ptr);
  if (tsize<=0 || tsize>l+extra)
    return;
  buf[0]=tsize%256;
  buf[1]=tsize/256;
  vector<unsigned char> V(buf,buf+tsize+2);
  V.swap(v);
}

struct fracfloat {
  float n,d;
  fracfloat(float n_,float d_):n(n_),d(d_){}
  fracfloat(float n_):n(n_),d(1){}
  void inv(){
 const float tmp=n; n=d; d=tmp; }
};

fracfloat & operator += (fracfloat & f,float x){
  f.n += f.d*x;
  return f;
}

// d must be positive
bool dfc(real_t d,double eps,vector<int> &v){
  //real_t d=os_RealCopy(&d_);
  if (eps<1e-12)
    eps=1e-12;
  real_t i,f;
  for (;;){
    double df=os_RealToFloat(&d);
    int di=int(df);
    if (di>=1024)
      return false;
    v.push_back(di);
    i=os_Int24ToReal(di);
    //dbg_printf("dfc df=%f di=%i i=%f\n",df,di,os_RealToFloat(&i));
    d=os_RealSub(&d,&i);
    df=os_RealToFloat(&d);
    //dbg_printf("dfc push=%i rem=%f\n",di,df);
    if (df<eps)
      return true;
    d=os_RealInv(&d);
    eps=eps/(df*df);
  }
}

// x must be positive
bool dfc2f(real_t x,double eps,int & n,int & d){
  vector<int> v;
  if (!dfc(x,eps,v) || v.empty())
    return false;
  fracfloat res(v.back());
  for (;;){
    //dbg_printf("dfc2f vback=%i res=%f/%f\n",v.back(),res.n,res.d);
    v.pop_back();
    if (v.empty()){
      real_t N=os_FloatToReal(res.n),D=os_FloatToReal(res.d);
      D=os_RealInv(&D);
      const real_t F=os_RealMul(&N,&D),E=os_RealSub(&F,&x);
      const float e=os_RealToFloat(&E);
      //dbg_printf("dfc2f N=%f D=%f F=%f E=%f err=%f\n",os_RealToFloat(&N),os_RealToFloat(&D),os_RealToFloat(&F),os_RealToFloat(&E),e);
      if (fabs(e)<eps)
        break;
      return false;
    }
    res.inv();
    res+=v.back();
  }
  n=res.n; d=res.d;
  return n==res.n && d==res.d;  
}
  
bool dfc2s(real_t x,double eps,char * buf){
  unsigned char * ptr = (unsigned char *) &x;
  //dbg_printf("size=%i %x %x %x %x %x %x %x %x %x\n",sizeof(x),ptr[0],ptr[1],ptr[2],ptr[3],ptr[4],ptr[5],ptr[6],ptr[7],ptr[8]);
  const bool neg=ptr[0]&0x80;
  ptr[0] &= 0x7f; // make it positive
  const int type=ptr[0];
  if (type==0x1c){ // internal format thanks to Adrien Bertrand
    const int subtype=(ptr[1]&0xf0)/16;
    const int deno=(ptr[1]&0xf)*100+((ptr[2]&0xf0)/16)*10+(ptr[2]&0xf);
    const int a=((ptr[3]&0xf0)/16)*100+(ptr[3]&0xf)*10+(ptr[4]&0xf0)/16;
    const int b=(ptr[4]&0xf)*100+((ptr[5]&0xf0)/16)*10+(ptr[5]&0xf);
    const int c=((ptr[6]&0xf0)/16)*100+(ptr[6]&0xf)*10+((ptr[7]&0xf0)/16);
    const int d=(ptr[7]&0xf)*100+((ptr[8]&0xf0)/16)*10+(ptr[8]&0xf);
    if (c==0 || d==0){
      char fmt[]=" %i*sqrt(%i)/%i";
      if (subtype/2)
        fmt[0]='-';
      sprintf(buf,fmt,a,b,deno);
    }
    else if (a==0 || b==0){
      char fmt[]=" %i*sqrt(%i)/%i";
      if (subtype%2)
        fmt[0]='-';
      sprintf(buf,fmt,c,d,deno);
    } else {
      dbg_printf("sqrt subtype=%i deno=%i a=%i b=%i c=%i d=%i\n",subtype,deno,a,b,c,d);
      if (d==1){
        char fmt[]="( %i*sqrt(%i)+%i)/%i";
        if (subtype/2)
          fmt[1]='-';
        if (subtype%2)
          fmt[13]='-';
        sprintf(buf,fmt,a,c,b,deno);
      }
      else if (c==1){
        char fmt[]="( %i+%i*sqrt(%i))/%i";
        if (subtype/2)
          fmt[1]='-';
        if (subtype%2)
          fmt[4]='-';
        sprintf(buf,fmt,a,b,d,deno);
      } else {
        char fmt[]="( %i*sqrt(%i)+%i*sqrt(%i))/%i";
        if (subtype/2)
          fmt[1]='-';
        if (subtype%2)
          fmt[13]='-';
        sprintf(buf,fmt,a,c,b,d,deno);
      }
    }
    int l=strlen(buf);
    if (l>2 && buf[l-2]=='/' && buf[l-1]=='1'){
      buf[l-2]=0;
      l-=2;
    }
    for (int i=0;i<l-1;++i){
      if (buf[i]=='1' && buf[i+1]=='*'){
        for (int j=i+2;j<l;++j){
          buf[j-2]=buf[j];
        }
        l-=2;
        buf[l]=0;
      }
    }
    //dbg_printf("sqrt %s\n",buf);
    return true;
  }
  const bool divbypi= (type==0x20 || type==0x21);
  if (divbypi)
    ptr[0]=0;
  //double xf=os_RealToFloat(&x); dbg_printf("dfc2s %f\n",xf);
  int n,d;
  if (!dfc2f(x,eps,n,d))
    return false;
  sprintf(buf,divbypi?(neg?"-%d/%d*pi":"%d/%d*pi"):(neg?"-%d/%d":"%d/%d"),n,d);
  return true;
}

// ti/vars.h
// int os_GetMatrixDims(const char *name, int *rows, int *cols)
// int os_GetMatrixElement(const char *name, int row, int col, real_t *value)
// row/col start at 1
// int os_SetMatrixDims(const char *name, int rows, int cols)
// int os_SetMatrixElement(const char *name, int row, int col, const real_t *value)
//
// ti/real.h
// int24_t os_RealToInt24(const real_t *arg)
// real_t os_Int24ToReal(int24_t arg)
// float os_RealToFloat(const real_t *arg)
// real_t os_FloatToReal(float arg)
string get_timatrix(int matrix_index){
  //dbg_printf("get matrix %i\n",i);
  string res;
  if (matrix_index < 0 || matrix_index > 9)
    return res;
  const char * tab[]={
    OS_VAR_MAT_A,OS_VAR_MAT_B,OS_VAR_MAT_C,OS_VAR_MAT_D,OS_VAR_MAT_E,
    OS_VAR_MAT_F,OS_VAR_MAT_G,OS_VAR_MAT_H,OS_VAR_MAT_I,OS_VAR_MAT_J,
  };
  const char * name = tab[matrix_index];
  int r=0,c=0,err=os_GetMatrixDims(name,&r,&c);
  //dbg_printf("get matrix err=%i r=%i c=%i\n",err,r,c);
  if (err || r==0 || c==0)
    return res;
  res += '[';
  real_t aij;
  for (int i=0;i<r;){
    res += '[';
    for (int j=0;j<c;){
      if (os_GetMatrixElement(name,i+1,j+1,&aij))
        return "";
      const float f=os_RealToFloat(&aij);
      const int fi=f;
      //dbg_printf("get matrixelem err=%i i=%i j=%i f=%f fi=%i\n",err,i,j,f,fi);
      char buf[256];
      if (f==fi)
        sprintf(buf,"%d",fi);
      else {
        if (!dfc2s(aij,1e-12,buf))
          sprintf(buf,"%f",f);
      }
      res += buf;
      ++j;
      if (j<c)
        res += ',';
    }
    res += ']';
    ++i;
    if (i<r)
      res += ',';
  }
  res +=']';
  //dbg_printf("get matrix %s\n",res.c_str());
  return res;
}

