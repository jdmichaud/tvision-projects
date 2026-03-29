#ifndef TVISION_BASE64_H
#define TVISION_BASE64_H

#include <tvision/ttypes.h>

/* Returns {output, encoded_length} */
TStringView tv_encode_base64(TStringView input, char *output);
/* Returns {output, decoded_length} */
TStringView tv_decode_base64(TStringView input, char *output);

#endif /* TVISION_BASE64_H */
