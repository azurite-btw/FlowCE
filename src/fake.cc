#include <stdlib.h>
#include "main.h"
#include <vector>
#include <inttypes.h>
extern "C"
size_t ti_Read(void *data, size_t size, size_t count, uint8_t handle){ return 0; }
extern "C"
int ti_GetC(uint8_t handle){ return 0;}
extern "C" int mp_token(const char * line){ return 1; }

extern "C" const char * const * mp_vars(){
  return nullptr;
}

int get_free_memory(){ return 2048; }

std::vector<logo_turtle> & turtle_stack(){
  static std::vector<logo_turtle> * ptr = new std::vector<logo_turtle>;
  return *ptr;
}

void displaylogo(){}

int parser_errorline;

logo_turtle & turtle(){
  static logo_turtle l;
  return l;
}

extern "C" int ctrl_c_interrupted(int exception);
int ctrl_c_interrupted(int exception){ return exception;}
