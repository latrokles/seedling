/*
  sub_editor.h
*/

#include "base.h"

/* ------ Gap Buffer Begin ------ */
/* --- Gap Buffer Decl --- */
typedef struct GapBuffer {
} GapBuffer;

/* --- Gap Buffer Impl --- */

/* ------ Gap Buffer End ------ */


/* ------ SubEditor Begin ------ */
/* --- SubEditor Decl --- */

/*
  Mechanism to communicate the outcome of certain operations.
*/
typedef struct Status {
  /* Whether or not the outcome was a success(true) or failure(false).
  bool is_ok;

  /* The error message for the failure case. Empty for success cases. */
  String8 err;
} Status;

/* --- SubEditor Impl --- */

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

/*
  The world contains all the buffers in use by the editor as a circular list of
  buffer descriptors (Buffer).
*/
typedef struct World {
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
} World;

World world_create();
Status world_destroy();
World world_load(String8 file_name);
Status world_save(String8 file_name);

/* ------ SubEditor End ------ */
