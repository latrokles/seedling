/*
  fooled.c - implementation of fooled text editor
*/
#include <stdlib.h>
#include <string.h>

#include "base.h"

/* ------ Gap Buffer Begin ------ */
/* --- Gap Buffer Decl --- */
#define GAP_SIZE_BYTES 512

typedef struct GapBuffer {
  /* text contents being edited */
  char *buf;

  /* start of the gap */
  i32 gap_start;

  /* end of the gap */
  i32 gap_end;

  /* size of the buffer. buffer + size gives us the end of the buffer */
  i32 size;
} GapBuffer;

/* Creates a GapBuffer */
GapBuffer gap_buffer_create();

/* Releases underlying memory and sets all fields to 0 */
void gap_buffer_destroy(GapBuffer *gb);

/* Inserts character at the start of the gap*/
void gap_buffer_insert(GapBuffer *gb, char c);

/* Removes character before the start of the gap and moves gap start */
void gap_buffer_backspace(GapBuffer *gb);

/* Prints the contents of the gap buffer */
void gap_buffer_print(GapBuffer *gb);

/* Returns the size of the gap */
i32 __gap_buffer_gap_size(GapBuffer *gb);

/* Grows the gap buffer */
void __gap_buffer_grow(GapBuffer *gb);

/* --- Gap Buffer Impl --- */
GapBuffer gap_buffer_create() {
  // the buffer is all gap at the start
  char *buf = malloc(GAP_SIZE_BYTES);

  return (GapBuffer){
    .buf = buf,
    .gap_start = 0,
    .gap_end = GAP_SIZE_BYTES,
    .size = GAP_SIZE_BYTES,
  };
}

void gap_buffer_destroy(GapBuffer *gb) {
  free(gb->buf);
  gb->gap_start = 0;
  gb->gap_end = 0;
  gb->size = 0;
}

void gap_buffer_insert(GapBuffer *gb, char c) {
  if (__gap_buffer_gap_size(gb) == 0) {
    __gap_buffer_grow(gb);
  }

  gb->buf[gb->gap_start++] = c;
}

void gap_buffer_backspace(GapBuffer *gb) {
  if (gb->gap_start == 0) {
    return;
  }
  gb->gap_start--;
}

void gap_buffer_print(GapBuffer *gb) {
  // print data to the left of the gap
  for (i32 li=0; li < gb->gap_start; li++) {
    printf("%c", gb->buf[li]);
  }

  // print the gap
  for (i32 gi = gb->gap_start; gi < gb->gap_end; gi++) {
    printf(" _ ");
  }

  // print data to the right of the gap
  for (i32 ri=gb->gap_end; ri < gb->size; ri++) {
    printf("%c", gb->buf[ri]);
  }
  printf("\n");
}

i32 __gap_buffer_gap_size(GapBuffer *gb) {
  return gb->gap_end - gb->gap_start;
}

void __gap_buffer_grow(GapBuffer *gb) {
  i32 new_size = gb->size * 2;
  char *new_buf = malloc(new_size);

  // copy text to the left of the gap
  memcpy(new_buf, gb->buf, gb->gap_start);

  // copy text to the right of the gap
  i32 right_side_len = gb->size - gb->gap_end;
  memcpy(
    gb->buf + new_size - right_side_len,
    gb->buf + right_side_len,
    right_side_len
  );

  // free old buffer
  free(gb->buf);
  gb->buf = new_buf;
  gb->gap_end = new_size - right_side_len;
  gb->size = new_size;
}

/* ------ Gap Buffer End ------ */


/* ------ SubEditor Begin ------ */
/* --- SubEditor Decl --- */

/*
  Mechanism to communicate the outcome of certain operations.
*/
typedef struct Status {
  /* Whether or not the outcome was a success(true) or failure(false). */
  bool is_ok;

  /* The error message for the failure case. Empty for success cases. */
  String8 err;
} Status;


/*
  Marks remember a position in a buffer. They are located between characters and
  can be normal - and move with insertion - or fixed - and remain in place
  despite insertion. The space between a mark and the point is the region.
*/
typedef struct Mark Mark;
struct Mark {
  /* Next mark in the chain. NULL marks the end of the chain */
  Mark *next_mark;

  /* Name of the mark. A way for user to refer to marks. */
  String8 mark_name;

  /* The mark's location in the buffer. */
  i32 mark_location;

  /* Whether a mark is a fixed mark (true) or a normal mark (false) */
  bool is_fixed;
};

/*
  Modes are set of alterations to the commands and - sometimes - appearance of
  the editor.
*/
typedef struct Mode Mode;
struct Mode {
  /* Next mode in the chain. NULL marks the end of the chain */
  Mode *next_mode;

  /* Name of the mode, it's added to the list of modes in effect. */
  String8 mode_name;

  /* Modifies buffer commands when the buffer commands are (re)created. */
  Status (*add_proc)();
};

/*
  A buffer tracks information about text being edited such as the text itself,
  file name, the location in the text (point), text attributes (# of lines,
  chars), any marks created, and whether or not the text has been changed,
  among others.
*/
typedef struct Buffer Buffer;
struct Buffer {
  /* Next buffer in the chain. The buffer chain is a circular list. */
  Buffer *next_chain_entry;

  /* Previous buffer in the chain. The buffer chain is a circular list. */
  Buffer *prev_chain_entry;

  // TODO what about buffers w/out a file?
  /* A way to refer to the buffer */
  String8 buffer_name;

  /*
    Name of the file associated with the buffer. Empty if no file is associated
  */
  String8 file_name;

  /* Current location in the buffer where editing operations are taking place */
  i32 point;

  /* Current line in the buffer */
  i32 curr_line;

  /* Total number of characters in the buffer (its length) */
  i32 char_count;

  /* Total lines of lines in the buffer */
  i32 line_count;

  /* Actual buffer contents */
  GapBuffer *contents;

  /* List of marks set in buffer. */
  Mark *mark_list;

  /* List of modes in effect for buffer */
  Mode *mode_list;

  /* Whether or not the buffer contents have been modified since last write. */
  bool has_changed;

  /*
    The last time at which the contents of the buffer and file are in sync. Can
    be used to determine whether contents of the file have been changed by
    another process and decide whether to reload contents and overwrite buffer
    or save contents and overwrite the file.
  */
  time_t last_file_sync_time;
};

/* Creates a new empty buffer with buffer_name */
Buffer buffer_create(String8 buffer_name);

/* Removes all characters and marks from buffer */
Status buffer_clear(Buffer *buffer);

/* Destroys buffer */
Status buffer_destroy(Buffer *buffer);

/*
  The editor contains all the buffers in use by the editor as a circular list of
  buffer descriptors (Buffer).
*/
typedef struct Editor {
  /* The circular list of buffer descriptors */
  Buffer *buffer_chain;

  /* The current buffer being edited/viewed */
  Buffer *current_buffer;

  /*
    The most recent edited buffer that is not the current buffer. This allows us
    to swap between two buffers easily irrespective of their position in the
    buffer chain.
  */
  Buffer *most_recent_buffer;
} Editor;

/*
  Create and initializes sub-editor state. On success, an empty buffer exists
  ("scratch"). If it fails only editor_destroy can be called to clean up.
*/
Editor editor_create();

/*
  Cleans up and destroys all sub-editor state. Once called, editor_create must
  be called before any other sub-editor call can be made.
*/
Status editor_destroy();

/* Saves all editor state to file_name */
Editor editor_load(String8 file_name);

/* Loads all editor state from file_name */
Status editor_save(String8 file_name);

/*
  Adds a new buffer with buffer_name. No two buffers can have the same name.
*/
Status editor_add_buffer(Editor *editor, String8 buffer_name);

/* Clears buffer with buffer_name */
Status editor_clear_buffer(Editor *editor, String8 buffer_name);

/*
  Removes buffer with buffer_name. If buffer is the current buffer, the next
  buffer in the chain becomes the current one. If no buffers are left in the
  chain, the "scratch" buffer is re-created.
*/
Status editor_remove_buffer(Editor *editor, String8 buffer_name);

/* Sets the current buffer to buffer with buffer_name */
Status editor_set_buffer(Editor *editor, String8 buffer_name);

/*
  Sets the current buffer to the next one in the chain and returns the name of
  the new buffer.
*/
String8 editor_set_next_buffer(Editor *editor);

/* Sets the name of the current buffer to buffer_name */
Status editor_set_buffer_name(Editor *editor, String8 buffer_name);

/* Returns the name of the current buffer */
String8 editor_get_buffer_name(Editor *editor);

/* Sets the point in the current buffer to a specified location */
Status editor_set_point(Editor *editor, i32 location);

/*
  Moves the point forward (count > 0) or backward (count < 0) in the current
  buffer by abs(count) characters.
*/
Status editor_move_point(Editor *editor, i32 count);

/* Returns the current location in the current buffer, 0-indexed. */
i32 editor_get_point(Editor *editor);

/*
  Returns the number of the line the point is on in the current buffer.
  1-indexed.
*/
i32 editor_get_line(Editor *editor);

/*
  Returns the location of the start of the current buffer.
  TODO shouldn't this always be 0 ?
*/
i32 editor_get_buffer_start(Editor *editor);

/* Returns the location of the end of the current buffer */
i32 editor_get_buffer_end(Editor *editor);

/*
  Returns
  - 1 if location1 is after location2
  - 0 if they are the same
  - -1 if location1 is before location 2
*/
i32 editor_compare_locations(Editor *editor, i32 location1, i32 location2);

/*
  Returns the number of characters between location and the beginning of the
  buffer.

  The point's percentage position can be computed by:

  ```
  f32 chars_behind_point = (f32)editor_location_to_count(
    &editor, editor_get_point(&editor)
  );
  f32 total_chars = ((f32)editor_get_number_of_chars(&editor));
  f32 point_pos_percent = (chars_behind_point * 100.) / total_chars;
  ```
*/
i32 editor_location_to_count(Editor *editor, i32 location);

/*
  Converts non-negative count to the corresponding location. The point can be
  set to a position specified by an absolute character count by:

  `editor_set_point(&editor, editor_count_to_location(&editor, count));`
*/
i32 editor_count_to_location(Editor *editor, i32 count);

/*
  TODO add mark related functions
  TODO add mode related functions
*/

/* - buffer related functions - */

/* Returns the character at point in the current buffer */
char editor_get_char(Editor *editor);

/*
  Returns a String8 with up to count characters from the point. The returned
  String8 may have a length less than count if the end of the buffer is reached
*/
String8 editor_get_string(MemoryArena *arena, Editor *editor, i32 count);

/* Returns the number of characters in the buffer. */
i32 editor_get_num_chars(Editor *editor);

/* Returns the number of lines in the buffer */
i32 editor_get_num_lines(Editor *editor);

/* - File related functions - */

/* Returns the file name currently associated with the current buffer */
String8 editor_get_file_name(Editor *editor);

/* Sets the file name for the current buffer */
Status editor_set_file_name(Editor *editor, String8 file_name);

/*
  Writes the buffer contents to the currently named file. The has_changed flag
  is reset and the last_file_sync_time is updated to current time.
*/
Status editor_write_buffer(Editor *editor);

/*
  Clears the current buffer and reads the currently named file into the current
  buffer. The has_changed flag is reset and the last_file_sync_time is updated
  to the current time.
*/
Status editor_read_buffer(Editor *editor);

/*
  Inserts the contetns of the specified file into the current buffer at point.
  The has_changed flag is reset and the last_file_sync_time is updated to the
  current time.
*/
Status editor_insert_into_buffer(Editor *editor, String8 file_name);

/*
  Returns true if the file has changed since it was last read or written, false
  otherwise.
*/
bool editor_has_file_changed(Editor *editor);

/*
  Sets the value of has_changed to the supplied value. Mostly used to clear
  modification information manually when the user is suer that any changes can
  be discarded. This is set by any insertion, deletion, or other changes to the
  buffer.
*/
void editor_changed(Editor *editor, bool has_changed);

/* Returns the modification information */
bool editor_has_changed(Editor *editor);
/* --- SubEditor Impl --- */

/* ------ SubEditor End ------ */
