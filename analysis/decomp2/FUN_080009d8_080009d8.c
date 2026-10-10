
undefined8 FUN_080009d8(undefined4 param_1)

{
  byte *pbVar1;
  char *pcVar2;
  int iVar3;
  uint uVar4;
  char cVar5;
  uint uVar6;
  int iVar7;
  bool bVar8;
  undefined4 local_1c;
  
  pcVar2 = DAT_08000a94;
  pbVar1 = DAT_08000a90;
  if (*DAT_08000a90 != 0xff) {
    *DAT_08000a98 = *DAT_08000a90;
    cVar5 = '\n';
    if (*DAT_08000a9c != '\0') {
      cVar5 = '2';
    }
    *pcVar2 = cVar5;
    *pbVar1 = 0xff;
  }
  iVar3 = DAT_08000aa0;
  if (*pcVar2 == '\0') {
    *(undefined4 *)(DAT_08000aa0 + 0x18) = 0x78;
    iVar7 = 0;
    do {
      bVar8 = false;
      local_1c = 8;
      uVar4 = 0;
      do {
        FUN_0800060c(10);
        uVar6 = *(uint *)(iVar3 + 0x10);
        if ((uVar6 & 0xf000) == uVar4) {
          if (bVar8) {
            uVar4 = uVar6 & 0x8000;
            if ((uVar6 & 0x8000) != 0) {
              if ((int)(uVar6 << 0x11) < 0) {
                if ((int)(uVar6 << 0x12) < 0) {
                  uVar4 = 3;
                  if ((int)(uVar6 << 0x13) < 0) break;
                }
                else {
                  uVar4 = 2;
                }
              }
              else {
                uVar4 = 1;
              }
            }
            uVar4 = (uint)*(byte *)(DAT_08000aa4 + iVar7 * 4 + uVar4);
            if (uVar4 != 0x13) goto LAB_08000a8a;
            break;
          }
          bVar8 = true;
        }
        else {
          bVar8 = false;
        }
        local_1c = local_1c + -1;
        uVar4 = uVar6 & 0xf000;
      } while (local_1c != 0);
      iVar7 = iVar7 + 1;
      if (iVar7 == 5) goto LAB_08000a60;
      *(undefined4 *)(iVar3 + 0x18) = 0x78;
      *(int *)(iVar3 + 0x28) = 1 << (7U - iVar7 & 0xff);
    } while( true );
  }
  *pcVar2 = *pcVar2 + -1;
  uVar4 = (uint)*DAT_08000a98;
LAB_08000a0a:
  return CONCAT44(param_1,uVar4);
LAB_08000a60:
  uVar4 = 0x13;
LAB_08000a8a:
  *(undefined4 *)(iVar3 + 0x18) = 0x78;
  goto LAB_08000a0a;
}


