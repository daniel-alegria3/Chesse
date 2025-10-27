#ifndef  LIST_H
#define  LIST_H

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

typedef void *Value;
typedef struct list_type *List;

List    list_create   ( );
bool    list_is_empty ( List l );
size_t  list_length   ( List l );
void    list_append   ( List l, Value target );
bool    list_insert   ( List l, Value target, size_t pos );
Value   list_get_item ( List l, size_t pos );
ssize_t list_index    ( List l, Value target );
bool    list_remove   ( List l, Value target );
Value   list_pop      ( List l, size_t pos );

#endif //LIST_H
