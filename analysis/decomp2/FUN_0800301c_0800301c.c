
void FUN_0800301c(void)

{
  short sVar1;
  short sVar2;
  char *pcVar3;
  byte *pbVar4;
  uint *puVar5;
  uint uVar6;
  int iVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  int iVar11;
  bool bVar12;
  
  pbVar4 = DAT_080030f0;
  pcVar3 = DAT_080030e8;
  if (*DAT_080030e8 == '\0') {
    return;
  }
  sVar1 = *DAT_080030ec;
  sVar2 = *(short *)DAT_080030f0 + sVar1;
  *(short *)DAT_080030f0 = sVar2;
  if (sVar1 < 1) {
    if ((sVar1 == 0) || (*DAT_080030f4 < sVar2)) goto LAB_08003044;
  }
  else if (sVar2 < *DAT_080030f4) goto LAB_08003044;
  *(short *)pbVar4 = *DAT_080030f4;
  *pcVar3 = '\0';
LAB_08003044:
  uVar10 = (uint)*pbVar4;
  if (uVar10 == 0) {
    *DAT_080030f8 = *DAT_080030f8 & 0xfffffffe;
    FUN_08002fe4(7);
    FUN_0800060c(1);
    *(undefined4 *)(DAT_080030fc + 0x28) = 0x100;
  }
  else {
    uVar8 = FUN_08000134(uVar10 * 0x40,0xff);
    iVar7 = DAT_08003104;
    uVar6 = DAT_08003100;
    uVar9 = 0;
    if (uVar10 == 0xff) {
      *DAT_080030f8 = *DAT_080030f8 & 0xfffffffe;
      FUN_08002fe4(7);
      *(undefined4 *)(DAT_080030fc + 0x18) = 0x100;
    }
    else {
      do {
        bVar12 = uVar8 <= uVar9;
        iVar11 = uVar9 * 4;
        uVar9 = uVar9 + 1;
        *(uint *)(iVar7 + iVar11) = (-(uint)bVar12 & uVar6) + 0x100;
        puVar5 = DAT_080030f8;
      } while (uVar9 != 0x40);
      if ((*DAT_080030f8 & 1) == 0) {
        FUN_08003000(7);
        *puVar5 = *puVar5 | 1;
      }
    }
  }
  return;
}


