#include <stddef.h>
#include <stdio.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <limits.h>
#include <string.h>

char *read_source(FILE *input, size_t *length) {
    size_t capacity = 64; // start size of buffer
    size_t cur_size = 0; // actually read
    
    // Create buffer   
    char* buffer = (char*) malloc(capacity);
    if (!buffer) {
        return NULL;
    }
    
    // Save to buffer
    int byte;
    while ((byte = fgetc(input)) != EOF) {
        if (cur_size + 1 >= capacity) {
            capacity *= 2;
            char* temp =(char*) realloc(buffer, capacity);
            if (!temp) {
                free(buffer);
                return NULL;
            }
            buffer = temp;
        }
        buffer[cur_size++] = (unsigned char)byte;
    }
           
    if (ferror(input)) {
        free(buffer);
        return NULL;
    }
    
    buffer[cur_size] = '\0';
    *length = cur_size;
    
    return buffer;
}

void emit_program(int value) {
    printf(
        "; expected result: %d\n"
        "bits 64\n"
        "section .text\n"
        "global main\n"
        "main:\n"
        "    mov eax, %d\n"
        "    ret\n",
        value, value
    );
}

size_t skip_spaces(const char* source, size_t position) {
  while (source[position] == ' ') {
    position++;
  }
  return position;
}

int scan_number(const char* source, size_t start, size_t* end, int* number) {
  size_t pos = start;
  if (!isdigit((unsigned char)source[pos])) {
    return 0;
  }

  int value = 0;
  while(isdigit((unsigned char)source[pos])) {
    int digit = source[pos] - '0';

    if (value > (INT_MAX - digit) / 10) {
      return 0;
    }

    value = value * 10 + digit;
    pos++;
  }

  *number = value;
  *end = pos;
  return 1;
}

static int is_word_char(char c) {
  unsigned char uc = (unsigned char)c;
  return isalnum(uc) || uc == '_';
}

int expect_piece(const char* source,  size_t* position, const char* text, int word, size_t* error) {
  size_t cur = skip_spaces(source, *position);
  size_t i = 0;

  while(text[i] != '\0') {
    if (text[i] != source[cur]) {
      if (error) *error = *position;
      return 0;
    }
    cur++;
    i++;
  }

  if (word && is_word_char(source[cur])) {
    if (error) *error = *position;
    return 0;
  }

  *position = cur;
  return 1;
}

int parse_return(const char *source, int *value, size_t *error) {
  const char* pieces[] = {"int", "main", "(", "void", ")", "{", "return"};
  const int words[]     = {1,     1,      0,   1,      0,   0,   1};

  size_t position = 0;

  for(size_t i = 0; i < sizeof(pieces) / sizeof((*pieces)); i++) {
    if (!expect_piece(source, &position, pieces[i], words[i], error)) return 0;
  }

  position = skip_spaces(source, position);

  size_t end;
  if (!scan_number(source, position, &end, value) || *value > 255) {
    if (error) *error = position;
    return 0;
  }
  position = end;

  if (!expect_piece(source, &position, ";", 0, error) || 
    !expect_piece(source, &position, "}", 0, error)) {
      return 0;
    }

  position = skip_spaces(source, position);
  if (source[position] != '\0') {
    if (error) *error = position;
    return 0;
  }

  return 1;
}

int main(void) {
  size_t length = 0;
  char* source = read_source(stdin, &length);
  if (!source) {
    fprintf(stderr, "Error: failed to read source\n");
    return 1;
  }

  // Check for null byte
  if (memchr(source, '\0', length) != NULL) {
    fprintf(stderr, "Error: null byte in input\n");
    free(source);
    return 1;
  }

  int value = 0;
  size_t error_pos = 0;
  if (!parse_return(source, &value, &error_pos)) {
    fprintf(stderr, "Syntax error at offset %zu\n", error_pos);
    free(source);
    return 1;
  }

  emit_program(value);
  free(source);
  return 0;
}