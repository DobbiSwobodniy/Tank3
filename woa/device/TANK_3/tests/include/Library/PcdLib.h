#ifndef TEST_PCD_LIB_H
#define TEST_PCD_LIB_H
extern unsigned char gIdentityDmaEnabled;
#define PcdMtkUfsIdentityDmaVerified 1
#define PcdGetBool(TokenName) ((BOOLEAN)gIdentityDmaEnabled)
#endif
