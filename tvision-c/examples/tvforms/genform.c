/*------------------------------------------------------------------*/
/*   Genform.c: Generate forms data files (C99 stub)                */
/*                                                                  */
/*   This would normally compile with either PHONENUM or PARTS      */
/*   defined to generate the .f32 resource files. In the C99        */
/*   version, resource file support is not yet available, so this   */
/*   is provided as a structural reference.                         */
/*------------------------------------------------------------------*/

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "forms.h"
#include "genparts.h"
#include "genphone.h"

/* TODO: genform would normally be a separate tool with its own main().
   Renamed to avoid duplicate main() when linked into tvforms. */
int genform_main(void)
{
    /* TODO: Full resource file generation requires fpstream and
       TResourceFile support, which is not yet in the C99 library.

       TSortedCollection *collection;
       TForm *f;
       void *p;

       printf("Creating %s\n", rezFileName);
       -- Create fpstream, TResourceFile --
       f = makeForm();
       r->put(f, "FormDialog");
       -- Insert data records into collection --
       r->put(collection, "FormData");
       tobject_destroy((TObject *)f);
       tobject_destroy((TObject *)collection);
       tobject_destroy((TObject *)r);
    */
    printf("genform: Resource file generation not yet supported in C99 library.\n");
    (void)rezFileName_parts;
    (void)rezFileName_phone;
    return 0;
}
