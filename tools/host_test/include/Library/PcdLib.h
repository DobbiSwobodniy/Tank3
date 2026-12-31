#ifndef HOST_PCD_LIB_H
#define HOST_PCD_LIB_H
extern unsigned char gAllowSipCalls;
#define PcdMtkUfsAllowSipCalls 1
#define PcdGetBool(TokenName) ((BOOLEAN)gAllowSipCalls)
#endif
