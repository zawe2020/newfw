
void FUN_0800d234(void)

{
  char *pcVar1;
  ushort *puVar2;
  byte *pbVar3;
  char cVar4;
  byte bVar5;
  byte bVar6;
  ushort uVar7;
  ushort uVar8;
  int iVar9;
  int iVar10;
  int extraout_r1;
  int extraout_r1_00;
  ushort *puVar11;
  char cVar12;
  uint uVar13;
  uint uVar14;
  uint uVar15;
  byte bVar16;
  int local_30;
  int local_2c;
  uint local_28;
  
  if ((*DAT_0800d42c == '\x01') && (*(char *)(*DAT_0800d430 + 0x32) != '\x03')) {
    iVar9 = FUN_08000c0c();
    puVar2 = DAT_0800d440;
    pcVar1 = DAT_0800d434;
    if ((iVar9 != 0) || ((*DAT_0800d438 != '\0' || (*DAT_0800d43c != '\0')))) {
      if (*DAT_0800d434 == '\0') {
        puVar11 = DAT_0800d440;
        cVar4 = '\x1e';
        do {
          cVar12 = cVar4;
          cVar4 = cVar12 + -1;
          *puVar11 = 200;
          puVar11 = puVar11 + 1;
        } while (cVar4 != '\0');
        *DAT_0800d444 = 0;
        *DAT_0800d448 = 200;
        *DAT_0800d44c = 0;
        *pcVar1 = cVar12;
      }
      pbVar3 = DAT_0800d444;
      uVar14 = (uint)*DAT_0800d444;
      if (*DAT_0800d44c < 7) {
        *DAT_0800d44c = *DAT_0800d44c + 1;
      }
      else {
        uVar7 = FUN_08004040(100);
        puVar2[uVar14] = uVar7;
      }
      if (puVar2[uVar14] == 0) {
        puVar2[uVar14] = 200;
      }
      FUN_08000240(uVar14 + 1,0x1e);
      cVar4 = *DAT_0800d450;
      *pbVar3 = (byte)extraout_r1;
      if ((cVar4 == '\0') || (*DAT_0800d454 != '\0')) {
        if (*DAT_0800d458 == '\0') {
          *DAT_0800d45c = 0;
          *DAT_0800d460 = 0;
          FUN_0800078c(5);
          iVar10 = FUN_08001ac0();
          iVar9 = DAT_0800d464;
          local_2c = 3;
          if (iVar10 != 0) {
            local_2c = 5;
          }
          iVar10 = local_2c * 0x80 + DAT_0800d464;
          FUN_0801a9f4(iVar10 + 6,0,0x76);
          cVar4 = 'v';
          iVar9 = (local_2c - 1U & 0x1f) * 0x80 + iVar9;
          do {
            cVar4 = cVar4 + -1;
            *(byte *)(iVar9 + 6) = *(byte *)(iVar9 + 6) & 0x7f;
            iVar9 = iVar9 + 1;
          } while (cVar4 != '\0');
          FUN_08003c5c((local_2c - 1U & 0xff) + 1 & 0xff);
          uVar15 = (uint)*puVar2;
          iVar9 = 1;
          uVar14 = uVar15;
          do {
            uVar7 = puVar2[iVar9];
            uVar8 = uVar7;
            if (uVar14 < uVar7) {
              uVar8 = (ushort)uVar14;
            }
            uVar14 = (uint)uVar8;
            if (uVar7 < uVar15) {
              uVar7 = (ushort)uVar15;
            }
            iVar9 = iVar9 + 1;
            uVar15 = (uint)uVar7;
          } while (iVar9 != 0x1e);
          uVar13 = (uint)*DAT_0800d448;
          if (uVar14 < uVar13) {
            uVar13 = (uVar13 - 1) - ((int)(uVar13 - uVar14) >> 3);
          }
          else {
            uVar13 = uVar13 + 2;
          }
          uVar14 = uVar13 & 0xffff;
          *DAT_0800d448 = (ushort)uVar13;
          local_28 = 0;
          if (uVar14 < uVar15) {
            local_28 = uVar15 - uVar14 & 0xffff;
          }
          local_30 = 0;
          do {
            bVar16 = 0x40;
            if (0x31 < local_28) {
              FUN_08000414(extraout_r1 + local_30,0x1e);
              uVar15 = 0;
              if (uVar14 < DAT_0800d440[extraout_r1_00]) {
                uVar15 = DAT_0800d440[extraout_r1_00] - uVar14 & 0xffff;
              }
              cVar4 = FUN_08000134(uVar15 * 7,local_28);
              bVar16 = 0x40;
              if (cVar4 != '\0') {
                bVar16 = (byte)(0x7f << (uint)(byte)(7 - cVar4)) & 0x7f;
              }
            }
            bVar5 = FUN_08000248(local_30 * 0x76,0x1e);
            bVar6 = FUN_08000248(local_30 * 0x76 + 0x76,0x1e);
            uVar13 = bVar5 + 6 & 0xff;
            uVar15 = uVar13;
            if ((bVar5 + 8 & 0xff) < (bVar6 + 5 & 0xff)) {
              uVar15 = bVar6 + 3 & 0xff;
            }
            for (; (uVar13 & 0xff) <= uVar15; uVar13 = uVar13 + 1) {
              *(byte *)(iVar10 + uVar13) = bVar16;
            }
            local_30 = local_30 + 1;
          } while (local_30 != 0x1e);
          FUN_08003c5c(local_2c + 1);
        }
      }
    }
  }
  else {
    *DAT_0800d434 = '\0';
  }
  return;
}


