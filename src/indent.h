/**
 * @file indent.h
 * prototypes for indent.cpp
 *
 * @author  Ben Gardner
 * @license GPL v2+
 */
#ifndef INDENT_H_INCLUDED
#define INDENT_H_INCLUDED

#include "uncrustify_types.h"


/**
 * Change the top-level indentation only by changing the column member in
 * the chunk structures.
 * The level indicator must already be set.
 *
 * @param align_again  whether to apply the existing alignments again at the end
 *                     (see quick_align_again())
 */
void indent_text(bool align_again = true);


/**
 * Indent the preprocessor stuff from column 1.
 * FIXME: This is broken if there is a comment or escaped newline
 * between '#' and 'define'.
 */
void indent_preproc();

/**
 *
 * @param pc      chunk at the start of the line
 * @param column  desired column
 */
void indent_to_column(Chunk *pc, size_t column);


/**
 * Same as indent_to_column, except we can move both ways
 *
 * @param pc      chunk at the start of the line
 * @param column  desired column
 */
void align_to_column(Chunk *pc, size_t column);


/**
 * Returns how many times align_to_column() has moved a line that ends inside
 * the parameter list of a prototype handled by align_func_params().
 * The continuation lines of such a prototype keep their old column until the
 * next indent_text().
 */
size_t get_moved_func_params_lines();


#endif /* INDENT_H_INCLUDED */
