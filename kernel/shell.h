#ifndef SHELL_H_
# define SHELL_H_

#include "tar.h"

void shellInit(tarHeader* tarFiles);
void shellInput(const char c);
void shellBackspace();
void shellDisplay();
void shellRun();

#endif
