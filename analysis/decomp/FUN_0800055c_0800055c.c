
void FUN_0800055c(uint param_1)

{
  byte bVar1;
  ushort uVar2;
  undefined1 *puVar3;
  short sVar4;
  undefined1 uVar5;
  
  if (*DAT_08000598 != param_1) {
    *DAT_08000598 = (byte)param_1;
    puVar3 = DAT_080005a4;
    bVar1 = *(byte *)(DAT_0800059c + param_1);
    *DAT_080005a0 = (ushort)bVar1;
    uVar2 = (ushort)bVar1 - *DAT_080005a8;
    uVar5 = 0;
    if (uVar2 != 0) {
      sVar4 = (short)uVar2 >> 4;
      if (0 < (short)uVar2) {
        sVar4 = -(short)((int)-(uint)uVar2 >> 4);
      }
      *DAT_080005ac = sVar4;
      uVar5 = 1;
    }
    *puVar3 = uVar5;
  }
  return;
}


