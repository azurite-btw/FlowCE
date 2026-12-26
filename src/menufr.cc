#include <string>
#include <giac/giacPCH.h>
#include <giac/input_lexer.h>
#include "calc.h"

#include <cstring>
#include <ctype.h>

#include "menuGUI.h"
#include "console.h"
#include "focus.h"
#if !defined std
#define std ustl
#endif
using namespace std;

// KhiCAS's menus as a page (focus_list). menu->selection starts at 1
int doMenu(Menu* menu, MenuItemIcon*) {
  const int n=menu->numitems;
  if (n<1)
    return MENU_RETURN_EXIT;
  const char ** lab=new const char *[2*n], ** hint=lab+n;
  for (int i=0;i<n;++i){
    char * t=strdup(menu->items[i].text), * e=t+strlen(t)-1;
    lab[i]=t;
    hint[i]=menu->items[i].type==MENUITEM_CHECKBOX?(menu->items[i].value?"on":"off"):0; // graph: Show axes
    if (char * p=e<t?0:*e==')'?strrchr(t,'('):*e==']'?strrchr(t,'['):0) // Config [mode]: the key or the size at the right
      if (p>t && p[-1]==' '){ p[-1]=*e=0; hint[i]=p+1; }
  }
  const int r=focus_list(menu->title,lab,n,menu->selection-1,hint);
  for (int i=0;i<n;++i) free((void *)lab[i]);
  delete[] lab;
  if (r<0)
    return MENU_RETURN_EXIT;
  menu->selection=r+1;
  return MENU_RETURN_SELECTION;
}

#define XCAS_ONLY 0
// CAT_CATEGORY_*: menuGUI.h

constexpr const char aide_khicas_string[]="Help";
const char shortcuts_string[]="Keys:\nF1 to F5: algebra, calculus, trig, symbols and more. With 2nd or alpha: more menus (lists, matrices, complex numbers...).\nmath: templates (fraction, root, integrals, limit, sum).\nup: your past calculations (left: the entry, right: its answer, enter: use it again; right on an answer: its steps). down: search every command.\nF4 on an answer: its other forms, if it has any (decimal, one fraction, factored...).\nenter on an answer: its steps, enter again: the next one. After an error: the line, to mend it.\nclear: erase the line (up right after it: undo); on an empty line, the answer.\n2nd quit: back here from any screen; here, quit (your session is kept).\n\nTyping:\n/ makes a fraction of what is before it. ^ opens an exponent; the right arrow leaves it. A ( right after / or ^ is that box, and ) closes what you opened: 1/(x+1) and x^(1/2) type as they read.\n(-) is a minus sign. del right after ) goes inside the brackets.\n\nGraphs:\nmore, then Graph: graphs the line (or the answer). In the graph: the arrows move, + and - zoom. F1: trace, then 2nd left and right for the key points. F2: zoom and window. F3: points (value, roots, extrema). F4: table of values. F5: more (tangent, area).\n\nClock:\nmode, then Set time.";
const char apropos_string[]="FlowCE " FLOWCE_VERSION " (2026): computer algebra for the TI-84 Plus CE, made for calculus, with step-by-step solutions. By Tommy Bell.\n\nLicense:\nFlowCE is free software under the GNU General Public License, version 3 or later: its source code is open, and it comes with no warranty.\n\nCredits:\nmath engine Giac (c) Bernard Parisse and contributors (Institut Fourier, Universite Grenoble Alpes). Console interface by G. Maia (gbl08ma.com), Mike Smith, Nemhardy, LePhenixNoir. Thanks to Adrien Bertrand, Xavier Andreani and the TI-83/84 development community, especially Jacob Young, commandblockguy and Matt Waltz.\n\nFonts: Atkinson Hyperlegible, STIX Two (SIL Open Font License).\n\nParts of 2.0 (the algebra steps, the graph screen, analyze, statistics, probability) were adapted from DeltaCE, a fork of FlowCE.";

// (DeltaCE) the English descriptions are packed (tools/catpack.py, src/catalog_text.h: 4 KB less):
// D("...") is a description's packed text, found at compile time; catalog_desc() expands it
#include "catalog_text.h"
static constexpr unsigned long cat_fnv(const char * s, unsigned long h) { return *s ? cat_fnv(s + 1, ((h ^ (unsigned char)*s) * 16777619ul) & 0xFFFFFFFFul) : h; }
static constexpr int cat_at(unsigned long h, int i) { return i == CAT_N ? -1 : cat_keys[i] == h ? i : cat_at(h, i + 1); }
template <int I> struct cat_index { static_assert(I >= 0, "a description is not in src/catalog_text.h: run tools/catpack.py"); enum { v = I }; };
#define D(s) (cat_text + cat_offs[cat_index<cat_at(cat_fnv(s, 2166136261ul), 0)>::v])
static void cat_put(unsigned char c, char *& o, char * end) { // (a loop: a call per pair took 0.15 s a letter in the search)
  unsigned char st[16], n = 0; // the second halves to come (the pairs nest 5 deep)
  for (;;) {
    while (const unsigned char k = cat_code[c]) {
      const auto & p = cat_pair[k - 1];
      if (n == sizeof(st)) return;
      st[n++] = p[1];
      c = p[0];
    }
    if (o < end) *o++ = c;
    if (!n) return;
    c = st[--n];
  }
}
// the search in the packed texts, without expanding them (that took 0.18 s of a letter's 0.27): t[s][c] is how many
// letters of the query are matched after the byte c when s were; a pair's is its halves' one after the other
void catalog_find_set(const char * q, int m, unsigned char (* t)[256]) {
  memset(t, 0, m * 256);
  for (int s = 0; s < m; ++s)
    for (int j = 0; j < m; ++j) { // on the letter q[j]: the longest start of q that ends there
      const unsigned char c = q[j];
      int n = s + 1;
      while (n && (q[n - 1] != (char)c || memcmp(q, q + s + 1 - n, n - 1))) --n;
      t[s][c] = (unsigned char)n;
      if (c >= 'a' && c <= 'z') t[s][c - 32] = (unsigned char)n;
    }
  for (int c = 1; c < 256; ++c) // (a pair's halves are lower codes, or plain bytes)
    if (const unsigned char k = cat_code[c]) {
      const auto & p = cat_pair[k - 1];
      for (int s = 0; s < m; ++s) { const unsigned char n = t[s][p[0]]; t[s][c] = n == m ? n : t[n][p[1]]; }
    }
}
bool catalog_find(const char * p, int m, const unsigned char (* t)[256]) {
  const unsigned char * r = t[0];
  while (const unsigned char c = *p++) {
    const unsigned char n = r[c];
    if (n == m) return true;
    r = t[n];
  }
  return false;
}
const char * catalog_desc(const char * p) {
  static char buf[480];
  if (!p) return p;
  char * o = buf;
  while (*p) cat_put((unsigned char)*p++, o, buf + sizeof(buf) - 1);
  *o = 0;
  return buf;
}
const catalogFunc completeCaten[] = { // list of all functions (including some not in any category)
  {" function def", "f(x):=", D("Definition of function."), "#\nf(x):=", nullptr, CAT_CATEGORY_PROG},
  {"!", "!", D("Logical not (prefix) or factorial of n (suffix)."), "#7!", "~!b", CAT_CATEGORY_PROGCMD},
  {"%", "%", D("a % b means a modulo b"), nullptr, nullptr, CAT_CATEGORY_ARIT | (CAT_CATEGORY_PROGCMD << 8)},
  {"&", "&", D("Logical and or +"), "#1&2", nullptr, CAT_CATEGORY_PROGCMD},
  {"=>", "=>", D("Store (sto key) or convert: 5=>a stores, x^4-1=>* factors, p=>+ partial fractions, sin(x)^2=>cos rewrites with cos."), "#5=>a", "#x^4-1=>*", CAT_CATEGORY_PROGCMD },
  {"a and b", " and ", D("Logical and"), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  {"a or b", " or ", D("Logical or"), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  {"abcuv(a,b,c)", nullptr, D("Finds 2 polynomials u,v such that a*u+b*v=c"),"x+1,x^2-2,x", nullptr, CAT_CATEGORY_POLYNOMIAL},
  {"abs(x)", nullptr, D("Absolute value or norm of x"), "-3", "[1,2,3]", CAT_CATEGORY_COMPLEXNUM | (CAT_CATEGORY_REAL<<8)},
  {"acos(x)", nullptr, D("Inverse cosine arccos(x), between 0 and pi."), "1/2", nullptr, CAT_CATEGORY_TRIG},
  {"analyze(f)", nullptr, D("Studies a function: domain, intercepts, symmetry, asymptotes, where it increases and decreases, extrema, concavity. Up and down go through the parts."), "x^3-3x", "(x^2-1)/(x-2)", CAT_CATEGORY_CALCULUS},
  {"append(l,x)", nullptr, D("Adds an element at the end of a list"),"[1,2,3],4", nullptr, CAT_CATEGORY_LIST},
  {"apply(f,l)", nullptr, D("Applies a function to each element of a list."), "x->x^2,[1,2,3]", nullptr, CAT_CATEGORY_LIST},
  {"approx(x)", nullptr, D("Decimal value of x."), "pi", nullptr, CAT_CATEGORY_REAL},
  {"arclength(f,a,b)", nullptr, D("Length of the curve y=f(x) from x=a to x=b; also x=g(y), a and b in y, or [x(t),y(t)] for t from a to b. Steps: enter after the answer."), "x^(3/2),0,4", "[cos(t),sin(t)],0,pi", CAT_CATEGORY_CALCULUS},
  {"area(f,g,a,b)", nullptr, D("Area between the curves y=f(x) and y=g(x) from x=a to x=b; a and b left empty: between the points where they meet. area(f,a,b): with the x-axis."), "x^2,x+2", "sin(x),cos(x),0,pi", CAT_CATEGORY_CALCULUS},
  {"arg(z)", nullptr, D("Angle of complex z."), "1+i", nullptr, CAT_CATEGORY_COMPLEXNUM},
  {"asc(string)", nullptr, D("List of ASCII codes of a string"), "\"Hello\"", nullptr, CAT_CATEGORY_ARIT},
  {"asin(x)", nullptr, D("Inverse sine arcsin(x), between -pi/2 and pi/2."), "1/2", nullptr, CAT_CATEGORY_TRIG},
  {"assume(hyp)", nullptr, D("Assumption on variable."), "x>1", "x>-1 and x<1", CAT_CATEGORY_PROGCMD},
  {"atan(x)", nullptr, D("Inverse tangent arctan(x), between -pi/2 and pi/2."), "1", nullptr, CAT_CATEGORY_TRIG},
  {"average(f,a,b)", nullptr, D("Average value of f on [a,b]: its integral divided by b-a."), "x^2,0,3", "sin(x),0,pi", CAT_CATEGORY_CALCULUS},
  {"axes", "axes", D("Axes visible or not axes=1 or 0"), "#axes=0", nullptr, CAT_CATEGORY_PROGCMD << 8},
  {"binomial(n,k,[p])", nullptr, D("Ways to choose k among n; with p, the odds of k successes."), "5,2", "10,3,0.5", CAT_CATEGORY_REAL},
  {"binompdf(n,p,k)", nullptr, D("Odds of exactly k successes in n tries. binomcdf(n,p,k): of k or fewer."), "10,0.5,3", nullptr, CAT_CATEGORY_REAL},
  {"black", "black", D("Display option"), "#display=black", nullptr, CAT_CATEGORY_OPTIONS},
  {"blue", "blue", D("Display option"), "#display=blue", nullptr, CAT_CATEGORY_OPTIONS},
  {"cases(f1,c1,f2,c2)", "cases(", D("Piecewise function: each piece, then its condition. Algebra, Applications has a form, with its value at x."), "x^2,x<0,x+1,x>=0", nullptr, CAT_CATEGORY_ALGEBRA},
  {"ceil(x)", nullptr, D("Smallest integer not less than x"), "1.2", nullptr, CAT_CATEGORY_REAL},
  {"cfactor(p)", nullptr, D("Factorization over C."), "x^4-1", nullptr, CAT_CATEGORY_ALGEBRA | (CAT_CATEGORY_COMPLEXNUM << 8)},
  {"char(list)", nullptr, D("Converts a list of ASCII codes to a string."), "[97,98,99]", nullptr, CAT_CATEGORY_ARIT},
  {"charpoly(M,x)", nullptr, D("Characteristic polynomial of matrix M in variable x."), "[[1,2],[3,4]],x", nullptr, CAT_CATEGORY_MATRIX},
  {"clearscreen()", "clearscreen()", D("Clear screen."), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  {"coeff(p,x,n)", nullptr, D("Coefficient of x^n in polynomial p."), nullptr, nullptr, CAT_CATEGORY_POLYNOMIAL},
  {"combfg(e,f,g)", nullptr, D("Two functions combined: f(g(x)), f+g... and the domain. Algebra, Applications has a form."), "f(g(x)),f=x^2,g=x+1", nullptr, CAT_CATEGORY_ALGEBRA},
  //{"comb(n,k)", 0, "Returns nCk", "10,4", 0, CAT_CATEGORY_REAL},
  {"conj(z)", nullptr, D("Complex conjugate of z."), "1+i", nullptr, CAT_CATEGORY_COMPLEXNUM},
#ifdef WITH_STATS
  {"correlation(X,Y)", nullptr, D("Correlation coefficient r of the points (X[i], Y[i]): from -1 to 1. Statistics (more menu) shows it with a fitted line."), "[1,2,3,4],[2,4,5,9]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"canonical_form(p)", nullptr, D("Completes the square: a(x-h)^2+k, the vertex form."), "x^2+4x+1", nullptr, CAT_CATEGORY_ALGEBRA | (CAT_CATEGORY_POLYNOMIAL << 8)},
  {"cos(x)", nullptr, D("Cosine."), "pi/3", nullptr, CAT_CATEGORY_TRIG},
  {"cosh(x)", nullptr, D("Hyperbolic cosine (e^x+e^-x)/2."), "0", nullptr, CAT_CATEGORY_TRIG},
  {"cot(x)", nullptr, D("Cotangent 1/tan(x)."), "pi/4", nullptr, CAT_CATEGORY_TRIG},
#ifdef WITH_STATS
  {"covariance(X,Y)", nullptr, D("Covariance of the points (X[i], Y[i])."), "[1,2,3],[2,4,7]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"cpartfrac(p,[x])", nullptr, D("Partial fraction decomposition over C."), "1/(x^4-1)", nullptr, CAT_CATEGORY_ALGEBRA | (CAT_CATEGORY_COMPLEXNUM << 8)},
  {"csc(x)", nullptr, D("Cosecant 1/sin(x)."), "pi/6", nullptr, CAT_CATEGORY_TRIG},
  {"cross(u,v)", nullptr, D("Cross product of two vectors."), "[1,2,3],[3,4,5]", nullptr, CAT_CATEGORY_MATRIX},
  {"csolve(equation,[x])", nullptr, D("Solve equation (or polynomial system) in exact mode over the complex numbers."),"x^2+x+1=0", nullptr, CAT_CATEGORY_SOLVE| (CAT_CATEGORY_COMPLEXNUM << 8)},
  {"cyan", "cyan", D("Display option"), "#display=cyan", nullptr, CAT_CATEGORY_OPTIONS},
  {"degree(p,[x])", nullptr, D("Degree of polynomial p in x."), "x^4-1", nullptr, CAT_CATEGORY_POLYNOMIAL},
#ifdef WITH_DESOLVE
  {"desolve(equation,x,y)", nullptr, D("Exact differential equation solving."), "desolve([y'+y=exp(x),y(0)=1])", "[y'=[[1,2],[2,1]]*y+[x,x+1],y(0)=[1,2]]", CAT_CATEGORY_SOLVE | (CAT_CATEGORY_CALCULUS << 8)},
#endif
  {"det(A)", nullptr, D("Determinant of matrix A."), "[[1,2],[3,4]]", nullptr, CAT_CATEGORY_MATRIX},
  {"diff(f,var,[n])", nullptr, D("Derivative of f in x, of order n (1 if left out): diff(sin(x),x), diff(x^3,x,2). f' works too. For the gradient, give a list of variables."), "sin(x),x", "sin(x^2),x,3", CAT_CATEGORY_CALCULUS},
  {"diffquot(f)", nullptr, D("The difference quotient (f(x+h)-f(x))/h, simplified. Steps: enter after the answer."), "x^2+3x", "1/x", CAT_CATEGORY_ALGEBRA | (CAT_CATEGORY_CALCULUS << 8)},
  {"draw_arc(x1,y1,rx,ry,theta1,theta2,c)", nullptr, D("Pixelised arc of ellipse."), "100,100,60,80,0,pi,magenta", nullptr, CAT_CATEGORY_PROGCMD},
  {"draw_circle(x1,y1,r,c)", nullptr, D("Pixelised circle. Option: filled"), "100,100,60,cyan+filled", nullptr, CAT_CATEGORY_PROGCMD},
  {"draw_line(x1,y1,x2,y2,c)", nullptr, D("Pixelised line."), "100,50,300,200,blue", nullptr, CAT_CATEGORY_PROGCMD},
  {"draw_pixel(x,y,color)", nullptr, D("Colors pixel x,y. Run draw_pixel() to synchronise screen."), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  {"draw_polygon([[x1,y1],...],c)", nullptr, D("Pixelised polygon."), "[[100,50],[30,20],[60,70]],red+filled", nullptr, CAT_CATEGORY_PROGCMD},
  {"draw_rectangle(x,y,w,h,c)", nullptr, D("Rectangle."), "100,50,30,20,red+filled", nullptr, CAT_CATEGORY_PROGCMD},
  {"draw_string(s,x,y,c)", nullptr, D("Draw string s at pixel x,y"), "\"Bonjour\",80,60", nullptr, CAT_CATEGORY_PROGCMD},
  {"dot(u,v)", nullptr, D("Dot product of two vectors."), "[1,2,3],[3,4,5]", nullptr, CAT_CATEGORY_MATRIX},
  {"egcd(A,B)", nullptr, D("Find polynomials U,V,D such that A*U+B*V=D=gcd(A,B)"),"x^2+3x+1,x^2-5x-1", nullptr, CAT_CATEGORY_POLYNOMIAL},
  //{"elif test", "elif ", D("Test cascade"), 0, 0, CAT_CATEGORY_PROG},
  {"egv(A)", nullptr, D("Eigenvectors of matrix A."), "[[1,2],[3,4]]", nullptr, CAT_CATEGORY_MATRIX},
  {"egvl(A)", nullptr, D("Eigenvalues of matrix A."), "[[1,2],[3,4]]", nullptr, CAT_CATEGORY_MATRIX },
  {"euler(n)",nullptr,D("Euler indicatrix: number of integers < n coprime with n"),"25",nullptr,CAT_CATEGORY_ARIT},
  {"eval(f)", nullptr, D("Evals f."), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  {"evalc(z)", nullptr, D("Write z=x+i*y."), "1/(1+i*sqrt(3))", nullptr, CAT_CATEGORY_COMPLEXNUM},
  {"exact(x)", nullptr, D("Converts x to an exact fraction."), "1.2", nullptr, CAT_CATEGORY_REAL},
  {"expand(p)", nullptr, D("Multiplies out: products and powers of sums."), "(x+1)*(x-2)", nullptr, CAT_CATEGORY_ALGEBRA | (CAT_CATEGORY_POLYNOMIAL << 8)},
  {"exp(x)", nullptr, D("Exponential e^x."), "1", nullptr, CAT_CATEGORY_REAL},
  {"exp2trig(expr)", nullptr, D("Convert complex exponentials to sin/cos"), "exp(i*x)", nullptr, CAT_CATEGORY_TRIG},
#ifdef WITH_STATS
  {"exponential_regression(X,Y)", nullptr, D("Best fit y = b*a^x through the points (X[i], Y[i]): returns a, b."), "[1,2,3,4],[2,4,9,15]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"extend(a,b)", nullptr, D("Merge 2 lists. Note that + does not merge lists, it adds vectors"),"[1,2],[3]", nullptr, CAT_CATEGORY_LIST},
  {"factor(p,[x])", nullptr, D("Factors polynomial p (run ifactor for an integer). Shortcut: p=>*"), "x^4-1", "x^6+1,sqrt(3)", CAT_CATEGORY_ALGEBRA| (CAT_CATEGORY_POLYNOMIAL << 8)},
  {"filled", "filled", D("Display option"), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  {"float(x)", nullptr, D("Converts x to a floating point value."), "pi", nullptr, CAT_CATEGORY_REAL},
  {"floor(x)", nullptr, D("Largest integer not greater than x"), "pi", nullptr, CAT_CATEGORY_REAL},
#ifdef WITH_DESOLVE
  {"fourier_an(f,x,T,n,a)", nullptr, D("Cosine Fourier coefficients of f"), "x^2,x,2*pi,n,-pi", nullptr, CAT_CATEGORY_CALCULUS},
  {"fourier_bn(f,x,T,n,a)", nullptr, D("Sine Fourier coefficients of f"), "x^2,x,2*pi,n,-pi", nullptr, CAT_CATEGORY_CALCULUS},
  {"fourier_cn(f,x,T,n,a)", nullptr, D("Exponential Fourier coefficients of f"), "x^2,x,2*pi,n,-pi", nullptr, CAT_CATEGORY_CALCULUS},
#endif
  //{"from math/... import *", "from math import *", D("Access to math or to random functions ([random]) or turtle with English commandnames [turtle]. Math import is not required in KhiCAS"), "#from random import *", "#from turtle import *", CAT_CATEGORY_PROG},
  {"fsolve(equation,x)", nullptr, D("Approx equation solving. In an interval: x=a..b instead of x."),"cos(x)=x,x=0..1", "cos(x)-x,x=0.0", CAT_CATEGORY_SOLVE},
  // {"function f(x):...", "function f(x) local y;   ffunction:;", D("Function definition."), "#function f(x) local y; y:=x^2; return y; ffunction:;", 0, CAT_CATEGORY_PROG},
  {"gcd(a,b,...)", nullptr, D("Greatest common divisor. See also iegcd and egcd for extended GCD."), "23,13", "x^2-1,x^3-1", CAT_CATEGORY_ARIT | (CAT_CATEGORY_POLYNOMIAL << 8)},
  {"green", "green", D("Display option"), "#display=green", nullptr, CAT_CATEGORY_OPTIONS},
  {"halftan(expr)", nullptr, D("Convert cos, sin, tan with tan(angle/2)."),"cos(x)", nullptr, CAT_CATEGORY_TRIG},
  {"iabcuv(a,b,c)", nullptr, D("Find 2 integers u,v such that a*u+b*v=c"),"23,13,15", nullptr, CAT_CATEGORY_ARIT},
  {"ichinrem([a,m],[b,n])", nullptr,D("Integer chinese remainder of a mod m and b mod n."), "[3,13],[2,7]", nullptr, CAT_CATEGORY_ARIT},
   {"idivis(n)", nullptr, D("Returns the list of divisors of an integer n."), "10", nullptr, CAT_CATEGORY_ARIT},
  {"idn(n)", nullptr, D("Identity matrix of order n"), "4", nullptr, CAT_CATEGORY_MATRIX},
  {"iegcd(a,b)", nullptr, D("Find integers u,v,d such that a*u+b*v=d=gcd(a,b)"),"23,13", nullptr, CAT_CATEGORY_ARIT},
  {"ifactor(n)", nullptr, D("Factorization of an integer (not too large!). Shortcut n=>*"), nullptr, nullptr, CAT_CATEGORY_ARIT},
#if defined WITH_DESOLVE || defined WITH_LAPLACE
  {"ilaplace(f,s,t)", nullptr, D("Inverse Laplace transform of f"), "s/(s^2+1),s,t", nullptr, CAT_CATEGORY_CALCULUS},
#endif
  {"im(z)", nullptr, D("Imaginary part."), "1+i", nullptr, CAT_CATEGORY_COMPLEXNUM},
  {"implicitdiff(eq,x,y)", nullptr, D("dy/dx for y a function of x given by an equation (implicit differentiation). Its steps on the steps screen."), "x^2+y^2=25,x,y", "x^3+y^3=6*x*y,x,y", CAT_CATEGORY_CALCULUS}, // (DeltaCE)
  {"inf", "inf", D("Plus infinity. -inf for minus infinity and infinity for unsigned/complex infinity."), "oo", nullptr, CAT_CATEGORY_CALCULUS},
  {"integrate(f,x,[a,b])", nullptr, D("Antiderivative of f: integrate(x*sin(x),x). Definite integral, with the bounds: integrate(x*sin(x),x,0,pi). Line integral: integrate([P,Q],[x,y],curve,tmin,tmax)."), "x*sin(x),x", "cos(x)/(1+x^4),x,0,inf", CAT_CATEGORY_CALCULUS},
  {"interp(X,Y)", nullptr, D("Lagrange interpolation at points (xi,yi) where X is the list of xi and Y of yi. If interp is passed as 3rd argument, returns the divided differences list."), "[1,2,3,4,5],[0,1,3,4,4]", "[1,2,3,4,5],[0,1,3,4,4],interp", CAT_CATEGORY_POLYNOMIAL},
  {"inv(A)", nullptr, D("Inverse of A."), "[[1,2],[3,4]]", nullptr, CAT_CATEGORY_MATRIX},
  {"invf(f)", nullptr, D("The inverse of the function f of x. Steps: enter after the answer."), "2x+3", "ln(x-1)", CAT_CATEGORY_ALGEBRA},
  {"iquo(a,b)", nullptr, D("Integer quotient of a and b."), "23,13", nullptr, CAT_CATEGORY_ARIT},
  {"irem(a,b)", nullptr,D("Integer remainder of a and b."), "23,13", nullptr, CAT_CATEGORY_ARIT},
  {"isprime(n)", nullptr, D("Returns 1 if n is prime, 0 otherwise."), "11", "10", CAT_CATEGORY_ARIT},
  //{"jordan(A)", 0, "Jordan normal form of matrix A, returns P and D such that P^-1*A*P=D", "[[1,2],[3,4]]", "[[1,1,-1,2,-1],[2,0,1,-4,-1],[0,1,1,1,1],[0,1,2,0,1],[0,0,-3,3,-1]]", CAT_CATEGORY_MATRIX},
  //{"laguerre(n,a,x)", 0, "n-ieme Laguerre polynomial (default a=0).", "10", 0, CAT_CATEGORY_POLYNOMIAL},
#if defined WITH_DESOLVE || defined WITH_LAPLACE
  {"laplace(f,t,s)", nullptr, D("Laplace transform of f"),"sin(t),t,s", nullptr, CAT_CATEGORY_CALCULUS},
#endif
  {"lcm(a,b,...)", nullptr, D("Least common multiple."), "23,13", "x^2-1,x^3-1", CAT_CATEGORY_ARIT | (CAT_CATEGORY_POLYNOMIAL << 8)},
  {"lcoeff(p,x)", nullptr, D("Leading coefficient of polynomial p in x."), "x^4-1", nullptr, CAT_CATEGORY_POLYNOMIAL},
  //{"legendre(n)", 0, "n-the Legendre polynomial.", "10", "10,t", CAT_CATEGORY_POLYNOMIAL},
  {"len(l)", nullptr, D("Size of a list."), "[3/2,2,1,1/2,3,2,3/2]", nullptr, CAT_CATEGORY_LIST},
  {"limit(f,x=a)", nullptr, D("Limit of f at x = a. Add 1 or -1 for unidirectional limits, e.g. limit(sin(x)/x,x=0) or limit(abs(x)/x,x=0,1)."), "sin(x)/x,x=0", "exp(-1/x),x=0,1", CAT_CATEGORY_CALCULUS},
#ifdef WITH_STATS
  {"linear_regression(X,Y)", nullptr, D("Best line y = a*x + b through the points (X[i], Y[i]): returns a, b. Statistics (more menu) shows it with r and r^2 and graphs it with the points."), "[1,2,3,4],[2,4,5,9]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"linsolve([eq1,eq2,..],[x,y,..])", nullptr, D("Linear system solving. May use the output of lu for O(n^2) solving (see example 2)."),"[x+y=1,x-y=2],[x,y]", "#p,l,u:=lu([[1,2],[3,4]]); linsolve(p,l,u,[5,6])", CAT_CATEGORY_SOLVE | (CAT_CATEGORY_LINALG <<8) | (CAT_CATEGORY_MATRIX << 16)},
  {"ln(x)", nullptr, D("Natural logarithm (base e)."), "e^2", nullptr, CAT_CATEGORY_REAL},
  {"log(x,[b])", nullptr, D("Logarithm in base 10, or in base b: log(8,2) is 3."), "100", "8,2", CAT_CATEGORY_REAL},
#ifdef WITH_STATS
  {"logarithmic_regression(X,Y)", nullptr, D("Best fit y = a*ln(x) + b through the points (X[i], Y[i]): returns a, b."), "[1,2,3,4],[1,3,4,5]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"lu(A)", nullptr, D("LU decomposition LU of matrix A, P*A=L*U"), "[[1,2],[3,4]]", nullptr, CAT_CATEGORY_MATRIX},
  {"magenta", "magenta", D("Display option"), "#display=magenta", nullptr, CAT_CATEGORY_OPTIONS},
  {"makelist(f,a,b)", nullptr, D("List of the values of f for x from a to b."), "x->x^2,1,5", nullptr, CAT_CATEGORY_LIST},
  {"map(f,l)", nullptr, D("Maps f on element of list l."),"lambda x:x*x,[1,2,3]", nullptr, CAT_CATEGORY_LIST},
  {"matpow(A,n)", nullptr, D("Returns matrix A^n"), "[[1,2],[3,4]],n","#assume(n>=1);matpow([[0,2],[0,4]],n)",  CAT_CATEGORY_MATRIX},
  {"matrix(r,c,func)", nullptr, D("Matrix from a defining function."), "2,3,(j,k)->j^k", nullptr, CAT_CATEGORY_MATRIX},
  {"max(a,b,...)", nullptr, D("Largest of the numbers."), "3,7,5", nullptr, CAT_CATEGORY_REAL},
#ifdef WITH_STATS
  {"mean(l)", nullptr, D("Mean (average) of the list l, exact when its values are. Statistics (more menu): data in L1 and L2."), "[1,2,3,4]", "L1", CAT_CATEGORY_LIST},
  {"median(l)", nullptr, D("Median of the list l."), "[3,1,4,1,5]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"min(a,b,...)", nullptr, D("Smallest of the numbers."), "3,7,5", nullptr, CAT_CATEGORY_REAL},
  {"mode(l)", nullptr, D("The most frequent values of the list l."), "[1,1,2]", nullptr, CAT_CATEGORY_LIST},
  {"mult_c_conjugate", nullptr, D("Multiplies by the complex conjugate."), "1+2*i", nullptr,  (CAT_CATEGORY_COMPLEXNUM << 8)},
  {"mult_conjugate", nullptr, D("Multiplies by the conjugate (rationalizes square roots)."), "sqrt(2)-sqrt(3)", nullptr, CAT_CATEGORY_ALGEBRA},
  {"normalcdf(a,b,m,s)", nullptr, D("Normal probability between a and b, mean m, deviation s (0 and 1 when left out)."), "-1,1", "60,80,70,5", CAT_CATEGORY_REAL},
  {"not(x)", nullptr, D("Logical not."), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  {"numer(x)", nullptr, D("Numerator of x."), "3/4", nullptr, CAT_CATEGORY_POLYNOMIAL},
#ifdef WITH_DESOLVE
  {"odesolve(f(t,y),[t,y],[t0,y0],t1)", nullptr, D("Approx. solution of differential equation y'=f(t,y) and y(t0)=y0, value for t=t1 (add curve to get intermediate values of y)"), "sin(t*y),[t,y],[0,1],2", "0..pi,(t,v)->{[-v[1],v[0]]},[0,1]", CAT_CATEGORY_SOLVE},
#endif
  {"partfrac(p,x)", nullptr, D("Partial fraction expansion. Shortcut p=>+"), "1/(x^4-1)", nullptr, CAT_CATEGORY_ALGEBRA},
  {"plot(expr,x)", nullptr, D("Graph of y = f(x), a list of up to 4, or equations in x and y"), "ln(x),x,0,5", "[x^2+y^2=25,y=x+1]", CAT_CATEGORY_PLOT},
  {"plotfield(f(x,y),[x,y])", nullptr, D("Slope field of y' = f(x,y); F3 points: solutions through points"), "x-y", "-x/y,[x=-3..3,y=-3..3]", CAT_CATEGORY_PLOT},
  {"plotode(f(x,y),[x0,y0])", nullptr, D("Slope field of y' = f(x,y) and the solution through (x0,y0)"), "x*y,[0,1]", "y-x,[x=-4..4,y],[0,1]", CAT_CATEGORY_PLOT},
  {"plotparam([x,y],t)", nullptr, D("Parametric x(t), y(t), t from 0 to 2pi; or add a,b: t from a to b"), "[cos(3t),sin(2t)],t", "[t^2,t^3],t,-2,2", CAT_CATEGORY_PLOT},
  {"plotpolar(r,theta)", nullptr, D("Polar r(theta), theta from 0 to 2pi; or add a,b: theta from a to b"),"1+cos(theta),theta", "sin(4*theta),theta,0,pi", CAT_CATEGORY_PLOT},
#ifdef WITH_STATS
  {"polynomial_regression(X,Y,n)", nullptr, D("Best polynomial of degree n through the points (X[i], Y[i]): its coefficients, highest power first."), "[1,2,3,4],[1,4,9,17],2", nullptr, CAT_CATEGORY_LIST},
  {"power_regression(X,Y)", nullptr, D("Best fit y = b*x^m through the points (X[i], Y[i]): returns m, b."), "[1,2,3,4],[1,3,8,16]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"powmod(a,n,p)", nullptr, D("Returns a^n mod p."),"123,456,789", nullptr, CAT_CATEGORY_ARIT},
  {"perm(n,k)", nullptr, D("Permutations: ordered choices of k among n."), "5,2", nullptr, CAT_CATEGORY_REAL},
  {"product(f,k,a,b)", nullptr, D("Product of f for k from a to b."), "k,k,1,5", nullptr, CAT_CATEGORY_CALCULUS},
  {"proot(p)", nullptr, D("Returns real and complex roots of polynomial p. Example proot([1,2.1,3,4.2]) or proot(x^3+2.1*x^2+3x+4.2)"), "x^3+2.1*x^2+3x+4.2", nullptr, CAT_CATEGORY_POLYNOMIAL},
  {"propfrac(f)", nullptr, D("Long division: quotient plus remainder over the divisor."), "(x^3+1)/(x-2)", nullptr, CAT_CATEGORY_ALGEBRA | (CAT_CATEGORY_POLYNOMIAL << 8)},
  {"purge(x)", nullptr, D("Clears stored variable x."), nullptr, nullptr, CAT_CATEGORY_PROGCMD},
  //{"python(f)", 0, "Displays f in Python syntax.", 0, 0, CAT_CATEGORY_PROGCMD},
  //{"python_compat(0|1|2)", 0, "python_compat(0) Xcas syntax, python_compat(1) Python syntax with ^ interpreted as power, python_compat(2) ^ as bit xor", "0", "1", CAT_CATEGORY_PROG},
  {"quo(p,q,[x])", nullptr, D("Quotient of synthetic division of polynomials p and q (variable x)."), nullptr, nullptr, CAT_CATEGORY_POLYNOMIAL},
  {"quote(x)", nullptr, D("Returns expression x unevaluated."), nullptr, nullptr, CAT_CATEGORY_ALGEBRA},
  //{"rand()", "rand()", D("Random real between 0 and 1"), 0, 0, CAT_CATEGORY_REAL},
  {"randint(a,b)", nullptr, D("Random integer between a and b."), "1,6", nullptr, CAT_CATEGORY_REAL},
  {"range(a,b)", nullptr, D("List of the integers from a to b, b left out."), "1,6", nullptr, CAT_CATEGORY_LIST},
  {"ranm(n,m,[loi,parametres])", nullptr, D("Random matrix with integer coefficients or according to a probability law (ranv for a vector). Examples ranm(2,3), ranm(3,2,binomial,20,.3), ranm(4,2,normald,0,1)"), "3,3","4,2,normald,0,1",  CAT_CATEGORY_MATRIX},
  {"ranv(n,[loi,parametres])", nullptr, D("Random vector."), "10","4,normald,0,1", CAT_CATEGORY_LINALG},
  {"ratnormal(x)", nullptr, D("Puts everything over a common denominator."), nullptr, nullptr, CAT_CATEGORY_ALGEBRA},
  {"re(z)", nullptr, D("Real part."), "1+i", nullptr, CAT_CATEGORY_COMPLEXNUM},
  {"red", "red", D("Display option"), "#display=red", nullptr, CAT_CATEGORY_OPTIONS},
  {"rem(p,q,[x])", nullptr, D("Remainder of synthetic division of polynomials p and q (variable x)"), nullptr, nullptr, CAT_CATEGORY_POLYNOMIAL},
  {"resultant(p,q,[x])", nullptr, D("Resultant in x of polynomials p and q."), "#P:=x^3+p*x+q;resultant(P,P',x);", nullptr, CAT_CATEGORY_POLYNOMIAL},
  {"round(x,[n])", nullptr, D("Rounds x to an integer, or to n decimals."), "2.345,2", nullptr, CAT_CATEGORY_REAL},
  //{"rsolve(equation,u(n),[init])", 0, "Solve a recurrence relation.","u(n+1)=2*u(n)+3,u(n),u(0)=1", "([u(n+1)=3*v(n)+u(n),v(n+1)=v(n)+u(n)],[u(n),v(n)],[u(0)=1,v(0)=2]", CAT_CATEGORY_SOLVE},
  {"rref(A)", nullptr, D("Row reduces matrix A (reduced row echelon form)."), "[[1,1,3],[1,-1,1]]", nullptr, CAT_CATEGORY_MATRIX},
  {"sec(x)", nullptr, D("Secant 1/cos(x)."), "pi/3", nullptr, CAT_CATEGORY_TRIG},
  {"seq(expr,var,a,b)", nullptr, D("Generates a list from an expression."),"j^2,j,1,10", nullptr, CAT_CATEGORY_PROGCMD},
  //{"si", "si  alors  sinon  fsi;", D("Test."), "#f(x):=si x>0 alors x; sinon -x; fsi;// valeur absolue", 0, CAT_CATEGORY_PROG},
  {"sign(x)", nullptr, D("Returns -1 if x is negative, 0 if x is zero and 1 if x is positive."), nullptr, nullptr, CAT_CATEGORY_REAL},
  {"simplify(expr)", nullptr, D("Returns expr in a simpler form. Shortcut expr=>/"), "sin(3x)/sin(x)", nullptr, CAT_CATEGORY_ALGEBRA},
  {"sin(x)", nullptr, D("Sine."), "pi/6", nullptr, CAT_CATEGORY_TRIG},
  {"sinh(x)", nullptr, D("Hyperbolic sine (e^x-e^-x)/2."), "0", nullptr, CAT_CATEGORY_TRIG},
  {"solve(equation,x)", nullptr, D("Exact solving of equation for x (or of a polynomial system). Run csolve for complex solutions, linsolve for a linear system."), "x^2-x-1=0,x", "[x^2-y^2=0,x^2-z^2=0],[x,y,z]", CAT_CATEGORY_SOLVE},
  {"sorted(l)", nullptr, D("Sorts a list."),"[3/2,2,1,1/2,3,2,3/2]", "[[1,2],[2,3],[4,3]],(x,y)->when(x[1]==y[1],x[0]>y[0],x[1]>y[1]", CAT_CATEGORY_LIST},
  {"sqrt(x)", nullptr, D("Square root."), "8", nullptr, CAT_CATEGORY_REAL},
#ifdef WITH_STATS
  {"stdDev(l)", nullptr, D("Sample standard deviation of the list l (divides by n-1). stddev(l): the population one."), "[2,4,4,4,5,5,7,9]", nullptr, CAT_CATEGORY_LIST},
  {"stddev(l)", nullptr, D("Population standard deviation of the list l (divides by n). stdDev(l): the sample one."), "[2,4,4,4,5,5,7,9]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"subst(a,b=c)", nullptr, D("Replaces b with c in a. Shortcut a(b=c)."), "x^2,x=3", nullptr, CAT_CATEGORY_ALGEBRA},
  {"sum(f,k,m,M)", nullptr, D("Summation of expression f for k from m to M. Example sum(k^2,k,1,n)=>*."), "k,k,1,n", nullptr, CAT_CATEGORY_CALCULUS},
  {"surfacearea(f,a,b,axis)", nullptr, D("Area of the surface made by turning y=f(x), a<=x<=b, around the axis y=c or x=c (y=0: the x-axis)."), "sqrt(x),1,4,y=0", "x^2,0,1,x=0", CAT_CATEGORY_CALCULUS},
  {"tabvar(f,[x=a..b])", nullptr, D("Table of variations of expression f, optional arguments variable x in interval a..b"), "sqrt(x^2+x+1)",  "[cos(t),sin(3t)],t", CAT_CATEGORY_CALCULUS},
  //{"tantque", "tantque  faire   ftantque;", D("While loop."), "#j:=13; tantque j!=1 faire j:=when(even(j),j/2,3j+1); print(j); ftantque;", 0, CAT_CATEGORY_PROG},
  {"tan(x)", nullptr, D("Tangent."), "pi/4", nullptr, CAT_CATEGORY_TRIG},
  {"tangent(f,a)", nullptr, D("Tangent line to y=f(x) at x=a. Steps: enter after the answer."), "x^2,2", "sin(x),0", CAT_CATEGORY_CALCULUS},
  {"tanh(x)", nullptr, D("Hyperbolic tangent."), "0", nullptr, CAT_CATEGORY_TRIG},
  {"taylor(f,x=a,n,[polynom])", nullptr, D("Taylor expansion of f of x at a order n, add parameter polynom to remove remainder term."),"sin(x),x=0,5", "sin(x),x=0,5,polynom", CAT_CATEGORY_CALCULUS},
  {"tchebyshev1(n)", nullptr, D("Tchebyshev polynomial 1st kind: cos(n*x)=T_n(cos(x))"), "10", nullptr, CAT_CATEGORY_POLYNOMIAL},
  {"tchebyshev2(n)", nullptr, D("Tchebyshev polynomial 2nd kind: sin((n+1)*x)=sin(x)*U_n(cos(x))"), "10", nullptr, CAT_CATEGORY_POLYNOMIAL},
  {"tcollect(expr)", nullptr, D("Linearize and collect trig functions."),"sin(x)+cos(x)", nullptr, CAT_CATEGORY_TRIG},
  {"texpand(expr)", nullptr, D("Expand trigonometric, exp and ln functions."),"sin(3x)", nullptr, CAT_CATEGORY_TRIG},
  {"time(cmd)", nullptr, D("Time to run a command or set the clock"),"int(1/(x^4+1),x)","8,0", CAT_CATEGORY_PROG},
  {"tlin(expr)", nullptr, D("Trigonometric linearization of expr."),"sin(x)^3", nullptr, CAT_CATEGORY_TRIG},
  {"trace(A)", nullptr, D("Trace of the matrix A."), "[[1,2],[3,4]]", nullptr, CAT_CATEGORY_MATRIX},
  {"tran(A)", nullptr, D("Transposes matrix A. Transconjugate command is trn(A) or A^*."), "[[1,2],[3,4]]", nullptr, CAT_CATEGORY_MATRIX},
  {"trig2exp(expr)", nullptr, D("Convert trigonometric functions to complex exponentials"),"cos(x)^3", nullptr, CAT_CATEGORY_TRIG},
  {"trigcos(expr)", nullptr, D("Convert sin^2 and tan^2 to cos^2."),"sin(x)^4", nullptr, CAT_CATEGORY_TRIG},
  {"trigsin(expr)", nullptr, D("Convert cos^2 and tan^2 to sin^2."),"cos(x)^4", nullptr, CAT_CATEGORY_TRIG},
  {"trigtan(expr)", nullptr, D("Convert cos^2 and sin^2 to tan^2."),"cos(x)^4", nullptr, CAT_CATEGORY_TRIG},
  {"tstep",nullptr, D("Parametric graph step"), "tstep=0.2", nullptr, CAT_CATEGORY_OPTIONS},
#ifdef WITH_STATS
  {"variance(l)", nullptr, D("Population variance of the list l (the square of stddev)."), "[2,4,4,4,5,5,7,9]", nullptr, CAT_CATEGORY_LIST},
#endif
  {"volume(f,g,a,b,axis)", nullptr, D("Volume of the solid made by turning the region between the curves around y=c or x=c. a and b left empty: where the curves meet. One curve: volume(f,a,b,axis)."), "x,x^2,y=0", "sqrt(x),0,4,y=0", CAT_CATEGORY_CALCULUS},
  {"xstep",nullptr, D("Funciton graph step"), "xstep=0.2", nullptr, CAT_CATEGORY_OPTIONS},
  //{"version", "version()", D("Khicas 1.5.0, (c) B. Parisse et al. www-fourier.ujf-grenoble.fr/~parisse\nLicense GPL version 2. Interface adapted from Eigenmath for Casio, G. Maia, http://gbl08ma.com. Do not use if CAS calculators are forbidden."), 0, 0, CAT_CATEGORY_PROGCMD},
  {"yellow", "yellow", D("Display option"), "#display=yellow", nullptr, CAT_CATEGORY_OPTIONS},
  {"|", "|", D("Logical or"), "#1|2", nullptr, CAT_CATEGORY_PROGCMD},
  {"~", "~", D("Complement"), "#~7", nullptr, CAT_CATEGORY_PROGCMD},
};

constexpr const int CAT_COMPLETE_COUNT=sizeof(completeCaten)/sizeof(catalogFunc);

const catalogFunc * catalog_entries(int & n){
  n=CAT_COMPLETE_COUNT;
  return completeCaten;
}

