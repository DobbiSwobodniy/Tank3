#include <assert.h>
#include <stdio.h>
#include "../edk2/Tank3ProPkg/Drivers/MtkUfsDmaIdentityBackend/MtkUfsDmaIdentityBackend.h"
unsigned char gIdentityDmaEnabled = 0;
int main(void) {
  TANK3_UFS_DMA_MAPPING_OPS ops; EFI_PHYSICAL_ADDRESS device; VOID *token; EFI_STATUS s;
  s=Tank3UfsDmaGetIdentityMappingOps(&ops); assert(s==EFI_UNSUPPORTED && ops.Map==NULL && ops.Unmap==NULL);
  gIdentityDmaEnabled=1; s=Tank3UfsDmaGetIdentityMappingOps(&ops); assert(s==EFI_SUCCESS && ops.Map && ops.Unmap);
  device=0; token=NULL; s=ops.Map(NULL,(VOID *)(UINTN)0x100000,4096,TRUE,&device,&token); assert(s==EFI_SUCCESS && device==0x100000 && token); assert(ops.Unmap(NULL,token)==EFI_SUCCESS);
  s=ops.Map(NULL,(VOID *)(UINTN)0x100001,4096,FALSE,&device,&token); assert(s==EFI_INVALID_PARAMETER);
  s=ops.Map(NULL,(VOID *)(UINTN)0x100000,4097,FALSE,&device,&token); assert(s==EFI_INVALID_PARAMETER);
  s=ops.Map(NULL,(VOID *)(UINTN)(TANK3_UFS_DMA_APERTURE_SIZE-4096),8192,FALSE,&device,&token); assert(s==EFI_INVALID_PARAMETER);
  device=0; token=NULL; s=ops.Map(NULL,(VOID *)(UINTN)(TANK3_UFS_DMA_APERTURE_SIZE-4096),4096,FALSE,&device,&token); assert(s==EFI_SUCCESS && device==TANK3_UFS_DMA_APERTURE_SIZE-4096); assert(ops.Unmap(NULL,token)==EFI_SUCCESS);
  puts("PASS: identity DMA backend fail-closed, range, alignment, token tests"); return 0;
}
