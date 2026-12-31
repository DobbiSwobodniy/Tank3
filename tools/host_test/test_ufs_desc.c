#include <assert.h>
#include <stdio.h>
#include <Uefi.h>
#include <MtkUfsDesc.h>
static void PutBe64(UINT8 *p,UINT64 v){for(UINTN i=0;i<8;i++)p[i]=(UINT8)(v>>(56U-(UINT32)(i*8U)));}
static void PutBe16(UINT8 *p,UINT16 v){p[0]=(UINT8)(v>>8);p[1]=(UINT8)v;}
int main(void){
 UINT8 Unit[0x23]={0},Device[0x40]={0},Geometry[0x48]={0};
 MTK_UFS_UNIT_INFO ui;MTK_UFS_DEVICE_INFO di;MTK_UFS_GEOMETRY_INFO gi;
 Unit[0]=sizeof(Unit);Unit[1]=UFS_QUERY_DESC_IDN_UNIT;Unit[2]=2;Unit[3]=1;Unit[4]=0;Unit[5]=0;Unit[6]=32;Unit[8]=2;Unit[0x0A]=12;
 PutBe64(Unit+UFS_UNIT_DESC_BLOCK_COUNT,0x100000ULL);Unit[UFS_UNIT_DESC_PROVISIONING]=1;
 assert(MtkUfsParseUnitDescriptor(Unit,sizeof(Unit),2,&ui)==EFI_SUCCESS);
 assert(ui.UnitIndex==2&&ui.Enabled&&ui.BlockSizeExponent==12&&ui.BlockSizeBytes==4096);
 assert(ui.LogicalBlockCount==0x100000ULL&&ui.CapacityBytes==0x100000000ULL&&ui.ProvisioningType==1);
 assert(MtkUfsParseUnitDescriptor(Unit,sizeof(Unit),1,&ui)==EFI_INVALID_PARAMETER);
 assert(MtkUfsParseUnitDescriptor(Unit,0x12,2,&ui)==EFI_BAD_BUFFER_SIZE);
 Unit[1]=UFS_QUERY_DESC_IDN_DEVICE;assert(MtkUfsParseUnitDescriptor(Unit,sizeof(Unit),2,&ui)==EFI_INVALID_PARAMETER);
 Unit[1]=UFS_QUERY_DESC_IDN_UNIT;Unit[0]=0x12;assert(MtkUfsParseUnitDescriptor(Unit,sizeof(Unit),2,&ui)==EFI_BAD_BUFFER_SIZE);
 Unit[0]=sizeof(Unit);Unit[0x0A]=8;assert(MtkUfsParseUnitDescriptor(Unit,sizeof(Unit),2,&ui)==EFI_UNSUPPORTED);
 Unit[0x0A]=17;assert(MtkUfsParseUnitDescriptor(Unit,sizeof(Unit),2,&ui)==EFI_UNSUPPORTED);
 Unit[0x0A]=12;PutBe64(Unit+UFS_UNIT_DESC_BLOCK_COUNT,0);assert(MtkUfsParseUnitDescriptor(Unit,sizeof(Unit),2,&ui)==EFI_DEVICE_ERROR);
 PutBe64(Unit+UFS_UNIT_DESC_BLOCK_COUNT,MAX_UINT64);assert(MtkUfsParseUnitDescriptor(Unit,sizeof(Unit),2,&ui)==EFI_DEVICE_ERROR);
 Device[0]=sizeof(Device);Device[1]=UFS_QUERY_DESC_IDN_DEVICE;Device[2]=3;Device[6]=4;Device[7]=2;PutBe16(Device+0x10,0x0310);
 assert(MtkUfsParseDeviceDescriptor(Device,sizeof(Device),&di)==EFI_SUCCESS);
 assert(di.DeviceType==3&&di.NumberOfLus==4&&di.NumberOfWellKnownLus==2&&di.SpecVersion==0x0310);
 assert(MtkUfsParseDeviceDescriptor(Device,0x11,&di)==EFI_BAD_BUFFER_SIZE);
 Geometry[0]=sizeof(Geometry);Geometry[1]=UFS_QUERY_DESC_IDN_GEOMETRY;PutBe64(Geometry+0x04,0x1000000000ULL);Geometry[0x0C]=4;
 assert(MtkUfsParseGeometryDescriptor(Geometry,sizeof(Geometry),&gi)==EFI_SUCCESS);
 assert(gi.DeviceCapacity==0x1000000000ULL&&gi.MaximumNumberOfLus==4);
 puts("PASS: UFS device/unit/geometry descriptor parsing and overflow checks");return 0;
}
