
void FUN_08003808(void)

{
  byte bVar1;
  char cVar2;
  byte *pbVar3;
  undefined4 uVar4;
  char *pcVar5;
  char *pcVar6;
  byte bVar7;
  uint uVar8;
  uint uVar9;
  undefined1 *puVar10;
  char cVar11;
  uint uVar12;
  int iVar13;
  uint uVar14;
  int local_2c;
  
  if (*DAT_0800390c != '\0') {
    *DAT_0800390c = *DAT_0800390c + -1;
    cVar11 = '\x10';
    do {
      local_2c = DAT_08003914;
      puVar10 = DAT_08003910;
      *DAT_08003910 = 0xff;
      puVar10[1] = 0xaa;
      puVar10[2] = 0x55;
      puVar10[3] = 2;
      puVar10[4] = 0;
      puVar10[5] = 9;
      pbVar3 = DAT_08003918;
      bVar1 = *DAT_08003918;
      puVar10[6] = bVar1;
      if (bVar1 >> 4 != 0) {
        local_2c = ((bVar1 >> 4) - 1) * 0x80 + DAT_0800391c;
      }
      uVar12 = (bVar1 & 0xf) * 8;
      cVar2 = *DAT_08003920;
      uVar8 = uVar12 + 8;
      do {
        uVar14 = 0;
        uVar9 = 0;
        do {
          if ((1 << (uVar12 >> 4) & (uint)*(byte *)(local_2c + (uVar12 & 0xf) * 8 + uVar14)) != 0) {
            uVar9 = uVar9 | 1 << (uVar14 & 0xff) & 0xffU;
          }
          bVar7 = (byte)uVar9;
          uVar14 = uVar14 + 1;
        } while (uVar14 != 8);
        if (cVar2 != '\0') {
          bVar7 = ~bVar7;
        }
        puVar10[7] = bVar7;
        uVar12 = uVar12 + 1 & 0xff;
        puVar10 = puVar10 + 1;
      } while (uVar8 != uVar12);
      *pbVar3 = bVar1 + 1 & 0x7f;
      uVar4 = DAT_08003924;
      puVar10 = DAT_08003910;
      DAT_08003910[0xf] = 10;
      *DAT_08003928 = uVar4;
      pcVar6 = DAT_08003934;
      pcVar5 = DAT_08003930;
      if (*DAT_0800392c == '\0') {
        FUN_08001e14(puVar10,0x10);
      }
      else if (*DAT_08003930 != '\0') {
        *DAT_08003934 = '\x01';
        FUN_08003328(0x81,puVar10,0x10);
        iVar13 = DAT_08003938;
        do {
          if (*pcVar6 == '\0') goto LAB_080038fc;
          iVar13 = iVar13 + -1;
        } while (iVar13 != 0);
        *pcVar6 = '\0';
        *pcVar5 = '\0';
      }
LAB_080038fc:
      cVar11 = cVar11 + -1;
    } while (cVar11 != '\0');
  }
  return;
}


