
undefined8 FUN_08004040(uint param_1)

{
  uint *puVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  
  iVar2 = DAT_080040d8;
  puVar1 = DAT_080040d4;
  *(undefined4 *)(DAT_080040d8 + 0x18) = 0x200;
  puVar1[10] = 0x100;
  FUN_0800060c(1);
  *(undefined4 *)(iVar2 + 0x28) = 0x200;
  FUN_08000644(param_1 | 0x80);
  *puVar1 = *puVar1 & DAT_080040dc;
  FUN_0800060c(1);
  iVar4 = 0x10;
  uVar3 = 0;
  do {
    uVar3 = (uVar3 & 0x7fff) << 1 | puVar1[4] >> 9 & 1;
    puVar1[6] = 0x100;
    FUN_0800060c(1);
    puVar1[10] = 0x100;
    iVar4 = iVar4 + -1;
    FUN_0800060c(1);
  } while (iVar4 != 0);
  *puVar1 = *puVar1 & DAT_080040dc | 0x40000;
  *(undefined4 *)(iVar2 + 0x18) = 0x200;
  FUN_0800060c(1);
  puVar1[6] = 0x100;
  iVar2 = DAT_080040e0;
  puVar1[6] = 0x200;
  *(short *)(param_1 * 2 + iVar2) = (short)uVar3;
  return CONCAT44(param_1,uVar3);
}


