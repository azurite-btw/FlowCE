#ifndef __FILEPROVIDER_H
#define __FILEPROVIDER_H

#include "menuGUI.h"

#include <string>
#define std ustl
std::string detokenize(const unsigned char * ptr,int len);
std::string get_tivar(const char * varname);
// source==s, target=t, returns size
int in_tokenize(const char * s,unsigned char * t);
void tokenize(const char * s,std::vector<unsigned char> & v);
std::string get_timatrix(int i);

#define MAX_FILENAME_SIZE 32 // 270 //full path with //fls0/, extension and everything
extern "C" int file_exists(const char * filename);
int get_filename(char * filename,const char * extension,const char * title=0); // title: the Focus prompt's ("Save as")

void save_console_state_smem(const char * filename);
bool load_console_state_smem(const char * filename);

#endif
