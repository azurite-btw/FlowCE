// steps.h - step-by-step solutions (the steps build, FlowCE.b84; tools/hostgiac -S): textbook
// rules for derivatives, integrals, limits, sums and Taylor series. giac computes every result;
// the walk decides which rule explains it, and a chain is shown only once checked.
#ifndef STEPS_H
#define STEPS_H
#include <giac/giacPCH.h>

// A step: its rule (steps_title, steps_math), its depth (a part of the step above it) and the
// parts its math line shows, in the variable v.
struct step_t { unsigned short rule; unsigned char depth, rel; giac::gen a, b, c, v; }; // (rel: an inequality's relation, steps.cc; over 255 rules)

// While one lives, only the letters g uses keep the values stored in them (5=>x): the ones it works in (diff's
// x, an equation's unknown) and the ones the steps bring in (u, t, k) are free. giac's table of values is set
// aside and put back at the end, whatever giac does to it meanwhile (assume, purge).
struct steps_free {
  giac::sym_tab * t; giac::context * c;
  bool both; // a letter with a value worked in and outside too: diff(x^2,x)+x
  steps_free(const giac::gen & g, const giac::context * contextptr, bool alone = true); // alone: also the unknown of an equation typed alone (false: x=7 stores)
  ~steps_free();
};

// The steps of input (parsed, not evaluated): diff, integrate, limit, sum or series, or an
// expression containing them. false: none (the chain could not be explained, or did not check).
bool steps_of(const giac::gen & input, std::vector<step_t> & out, const giac::context * contextptr);

// The rule's title ("" for a step that continues the one above) and the formula it applies
// (0 for none); the step's math line (its rule's template filled with its parts).
const char * steps_title(const step_t & s);
const char * steps_formula(const step_t & s);
giac::gen steps_math(const step_t & s, const giac::context * contextptr);
// input as the steps write it (- and / as + and *: 1-x^2, not 1-(x^2) as parsed)
giac::gen steps_problem(const giac::gen & input, const giac::context * contextptr);
int steps_user_series(const char * s, const giac::context * contextptr); // f(1) of a function defined as a series
giac::gen steps_fixvar(const giac::gen & g, const giac::context * contextptr); // lim of n^2/3^n in the x template: n
giac::gen steps_epow(const giac::gen & g, const giac::context * contextptr); // e*e^2 as e^3: e's powers of numbers together
bool steps_seqdef(const giac::gen & g, const giac::context * contextptr); // (M2) a(1)=3, a(n+1)=a(n)+2n kept: a sequence
giac::gen steps_seqval(const giac::gen & g, const giac::context * contextptr); // (M2) a(3) of that sequence: 9
// (DeltaCE) the answer the steps end with when it is not the console's (a division typed with a
// remainder: quotient plus remainder over the divisor, not the fraction as typed)
bool steps_answer(const std::vector<step_t> & v, giac::gen & r);
// (DeltaCE) a problem with more than one method (a division: long division, synthetic division,
// factor and cancel): steps_of takes method steps_method (0: the usual one, counted modulo theirs)
// and sets steps_methods (their number, 0 or 1: one way) and steps_method_name (the one taken)
extern int steps_method, steps_methods;
#if defined FLOWCE_VECTORS || defined HOSTGIAC
extern const int steps_m3_rule0, steps_m3_noalign; // (the vectors' rules: from this one on; a line not aligned)
#endif
extern const char * steps_method_name;
// answer.cc: a power series giac has no value for: its interval of convergence by the steps'
// ratio test ((x>-2) and (x<4)), 0 if none
giac::gen steps_series_value(const giac::gen & s, const giac::context * contextptr);
// answer.cc: series(f,x,a,inf) as f's Taylor series in summation notation (by the known series),
// subst(diff(f,x,n),x=a) (f^(n)(a) typed, n >= 3) from the series' coefficient; undef if none
giac::gen steps_series_answer(const giac::gen & g, const giac::context * contextptr);
giac::gen steps_pw_value(const giac::gen & g, const giac::context * contextptr); // answer.cc: a piecewise function's derivative, antiderivative; 0: not one
giac::gen steps_de_value(const giac::gen & input, const giac::gen & s, const giac::context * contextptr); // desolve's solutions s: those through the given point, some giac leaves undone
giac::gen steps_iq_points(const giac::gen & g, const giac::context * contextptr); // two curves' common points; 0: not worked out
int steps_la_able(const char * s, const char * ans, const giac::context * contextptr); // rref(A), inv, det, eigenvalues, a limit in two letters (steps_la.inc); -1: another problem
int steps_root_able(const char * s, const giac::context * contextptr); // an inequality with a square root of a line (root_ineq)
int steps_iq_able(const char * s, const giac::context * contextptr); // a system of inequalities in two letters (steps_iq.inc)
int steps_lp_able(const char * s, const giac::context * contextptr); // laplace(...), ilaplace(...): from the table (steps_lp.inc)
int steps_de_able(const char * s, const giac::context * contextptr); // desolve(...): first order, separable or linear (steps_de.inc)
void steps_forget(); // the limits remembered for this input
// (DeltaCE) a step drawn as a table (synthetic division): its cells, a tab between cells, a newline
// between rows, \1 before a cell new in this step; "" for a step drawn as math
std::string steps_table(const step_t & s, const giac::context * contextptr);
#endif
