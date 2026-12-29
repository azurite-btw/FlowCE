"""patch.py <tree>: the PC build's tree (tools/hostgiac) for a 32-bit ARM: a gen of 12 bytes (an 8-byte value aligned to 4, then
subtype and type) with full doubles as on the PC, its static twins alias_* the same, and pointers of 32 bits."""
import sys
def ed(f, *p):
    f = f'{sys.argv[1]}/{f}'; t = open(f).read()
    for a, b, n in p:
        assert t.count(a) == n, (f, a, t.count(a)); t = t.replace(a, b)
    open(f, 'w').write(t)
ed('giac/dispatch.h', ('(defined __amd64 || defined x86_64)', '(defined __amd64 || defined x86_64 || defined __arm__)', 1)) # (not in first.h, where it undoes the static tables)
ed('giac/gen.h',
   ('((size_t)1<<62)', '((size_t)1<<30) // (32 bits: neither the archive nor RAM is there)', 1),
   ('  class gen {\n  public:\n    union {', '  typedef double double4 __attribute__((aligned(4))); // (aligned to 8: 16 bytes each)\n  class gen {\n  public:\n    union {', 1),
   ('      double _DOUBLE_val; // immediate', '      double4 _DOUBLE_val; // immediate', 1),
   ('''    size_t value;
    signed char subtype;
    unsigned char type;  // see dispatch.h
  };
#else''', '''    size_t value; int pad;
    signed char subtype;
    unsigned char type;  // see dispatch.h
  };
  static_assert(sizeof(alias_gen)==12 && sizeof(gen)==12,"gen and alias_gen");
#else''', 1),
   ('alias_gen name={size_t(ptr),subtype,type};', 'alias_gen name={size_t(ptr),0,subtype,type};', 1),
   ('(unary_function_eval *)sommet,size_t(ptr),subtype,type};', '(unary_function_eval *)sommet,size_t(ptr),0,subtype,type};', 1),
   ('{size_t(numptr),numsubtype', '{size_t(numptr),0,numsubtype', 1), ('{size_t(denptr),densubtype', '{size_t(denptr),0,densubtype', 1),
   ('{size_t(reptr),resubtype', '{size_t(reptr),0,resubtype', 2), ('{size_t(imptr),imsubtype', '{size_t(imptr),0,imsubtype', 2),
   ('#ifdef HOSTGIAC\n    size_t value ;\n', '#ifdef HOSTGIAC\n    size_t value ; int pad;\n', 1))
ed('ustl/config.h', ('#define SIZE_OF_LONG 8', '#define SIZE_OF_LONG 4', 1), ('#define SIZE_OF_POINTER 8', '#define SIZE_OF_POINTER 4', 1),
   ('#define SIZE_OF_SIZE_T 8', '#define SIZE_OF_SIZE_T 4', 1), ('#define SIZE_T_IS_LONG 1\n#else', '#else', 1))
ed('giac/input_lexer.h', ('    size_t _FUNC_; // unary_function_ptr *', '    unsigned long long _FUNC_ __attribute__((packed,aligned(4))); // (as wide as a gen\'s value) unary_function_ptr *', 1),
   ('  extern const charptr_gen_unary builtin', '  static_assert(sizeof(charptr_gen_unary)==sizeof(std::pair<const char *,gen>),"command table");\n  extern const charptr_gen_unary builtin', 1))
