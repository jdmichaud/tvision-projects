/*------------------------------------------------------------*/
/* filename -       newstr.c                                  */
/*                                                            */
/* function(s)                                                */
/*                  tv_new_str helper function                 */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

char *tv_new_str(const char *s)
{
    if (s == NULL)
        return NULL;
    size_t len = strlen(s);
    char *temp = (char *)malloc(len + 1);
    if (temp != NULL)
    {
        memcpy(temp, s, len);
        temp[len] = '\0';
    }
    return temp;
}
