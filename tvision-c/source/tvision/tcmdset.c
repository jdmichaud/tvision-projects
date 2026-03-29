/*------------------------------------------------------------*/
/* filename - tcmdset.c                                      */
/*                                                           */
/* function(s)                                               */
/*                  TCommandSet member functions              */
/*------------------------------------------------------------*/

#include <tvision/drawbuf.h>
#include <string.h>

void tcmdset_init(TCommandSet *self)
{
    memset(self->cmds, 0, sizeof(self->cmds));
}

void tcmdset_copy(TCommandSet *self, const TCommandSet *other)
{
    memcpy(self->cmds, other->cmds, sizeof(self->cmds));
}

Boolean tcmdset_has(const TCommandSet *self, int cmd)
{
    int byteIdx = (cmd >> 3) & 0x1F;
    int bitMask = 1 << (cmd & 7);
    return (self->cmds[byteIdx] & bitMask) ? True : False;
}

void tcmdset_enable_cmd(TCommandSet *self, int cmd)
{
    int byteIdx = (cmd >> 3) & 0x1F;
    int bitMask = 1 << (cmd & 7);
    self->cmds[byteIdx] |= (uchar)bitMask;
}

void tcmdset_disable_cmd(TCommandSet *self, int cmd)
{
    int byteIdx = (cmd >> 3) & 0x1F;
    int bitMask = 1 << (cmd & 7);
    self->cmds[byteIdx] &= (uchar)~bitMask;
}

void tcmdset_enable_set(TCommandSet *self, const TCommandSet *other)
{
    int i;
    for (i = 0; i < 32; i++)
        self->cmds[i] |= other->cmds[i];
}

void tcmdset_disable_set(TCommandSet *self, const TCommandSet *other)
{
    int i;
    for (i = 0; i < 32; i++)
        self->cmds[i] &= ~(other->cmds[i]);
}

Boolean tcmdset_is_empty(const TCommandSet *self)
{
    int i;
    for (i = 0; i < 32; i++)
        if (self->cmds[i] != 0)
            return False;
    return True;
}
