#include "test.h"
#include <tvision/internal/base64.h>

TEST(Base64, ShouldDecodeProperly)
{
    struct { const char *input; const char *expected; } testCases[] = {
        { ""        , ""       },
        { "Zg=="    , "f"      },
        { "Zm8="    , "fo"     },
        { "Zm9v"    , "foo"    },
        { "Zm9vYg==", "foob"   },
        { "Zm9vYmE=", "fooba"  },
        { "Zm9vYmFy", "foobar" },
        { "Zg"      , "f"      },
        { "Zm8"     , "fo"     },
        { "Zm9vYg"  , "foob"   },
        { "Zm9vYmE" , "fooba"  },
    };
    size_t count = sizeof(testCases) / sizeof(testCases[0]);
    size_t i;
    for (i = 0; i < count; i++)
    {
        char buf[64];
        TStringView result = tv_decode_base64(tv_sv(testCases[i].input), buf);
        EXPECT_SV_EQ(result, tv_sv(testCases[i].expected));
    }
}

TEST(Base64, ShouldEncodeProperly)
{
    struct { const char *input; const char *expected; } testCases[] = {
        { ""      , ""         },
        { "f"     , "Zg=="     },
        { "fo"    , "Zm8="     },
        { "foo"   , "Zm9v"     },
        { "foob"  , "Zm9vYg==" },
        { "fooba" , "Zm9vYmE=" },
        { "foobar", "Zm9vYmFy" },
    };
    size_t count = sizeof(testCases) / sizeof(testCases[0]);
    size_t i;
    for (i = 0; i < count; i++)
    {
        char buf[64];
        TStringView result = tv_encode_base64(tv_sv(testCases[i].input), buf);
        EXPECT_SV_EQ(result, tv_sv(testCases[i].expected));
    }
}
