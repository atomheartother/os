#include "shell.h"
#include "kstring.h"
#include "screen.h"
#include "kmem.h"

#define BUFFER_SIZE 32

static char buffer[BUFFER_SIZE];
static unsigned int bufferIdx;
static unsigned int messageEnd;
static tarHeader* tarFiles;

void shellInit(tarHeader* initRd) {
  bufferIdx = 0;
  messageEnd = 0;
  shellDisplay();
  tarFiles = initRd;
}

void shellInput(const char c) {
  if (bufferIdx >= BUFFER_SIZE) {
    return;
  }
  buffer[bufferIdx++] = c;
  messageEnd += 1;
  printChar(c);
}

void shellBackspace() {
  if (bufferIdx <= 0) {
    return;
  }
  buffer[--messageEnd] = 0;
  bufferIdx -= 1;
  backspace();
}

// Completely refresh the shell display
void shellDisplay() {
  printMessageOverLine("> ", FG_BRIGHT | FG_Red);
  if (messageEnd > 0) {
    buffer[messageEnd] = 0;
    printMessage(buffer);
  }
}

void shellRun() {
  newline();
  if (messageEnd > 0) {
    buffer[messageEnd] = 0;
    if (!strncmp(buffer, "cat ", 4)) {
        // Print file
        char* filename = buffer + 4;
        while (*filename == ' ') {
            filename += 1;
        }
        // Find the file
        tarHeader* file = getFileByName(tarFiles, filename);
        if (!file) {
            printMessage("cat: Can't find this file, sorry 3:<");
            newline();
            shellInit(tarFiles);
            return;
        }
        char* contents = getTarContentStart(file);
        printLen(contents, intFromTarOctal(file->size, 12));
    }
    else if (!strncmp(buffer, "ls", 2)) {
        tarHeader* file = tarFiles;
        while (*(file->name)) {
            printMessage(file->name);
            newline();
            file = getNextTarHeader(file);
        }
    }
  }
  shellInit(tarFiles);
}
