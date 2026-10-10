
void FUN_0800a05c(int param_1)

{
  ushort uVar1;
  byte bVar2;
  byte *pbVar3;
  undefined4 *puVar4;
  ushort *puVar5;
  short *psVar6;
  int iVar7;
  char cVar8;
  byte bVar9;
  undefined2 uVar10;
  undefined4 uVar11;
  uint uVar12;
  undefined4 uVar13;
  int iVar14;
  int iVar15;
  char cVar16;
  undefined4 extraout_r1;
  char *pcVar17;
  undefined1 uVar18;
  char *pcVar19;
  int iVar20;
  int iVar21;
  byte bVar22;
  undefined1 *puVar23;
  uint uVar24;
  uint uVar25;
  int *piVar26;
  uint uVar27;
  int iVar28;
  uint local_e4;
  char local_d8 [10];
  char acStack_ce [13];
  char acStack_c1 [10];
  undefined1 local_b7;
  undefined1 auStack_b4 [16];
  undefined1 auStack_a4 [20];
  undefined1 local_90 [20];
  char local_7c [20];
  char acStack_68 [20];
  undefined1 auStack_54 [20];
  undefined1 auStack_40 [20];
  char acStack_2c [24];
  
  if (DAT_0800a1d0 < (uint)(param_1 + DAT_0800a1cc)) {
    param_1 = *DAT_0800a1d4;
  }
  else {
    *DAT_0800a1d4 = param_1;
  }
  uVar11 = FUN_08000134(param_1,DAT_0800a1d8);
  FUN_08000240(param_1,DAT_0800a1d8);
  FUN_0800837c(auStack_a4,0x12,DAT_0800a1dc,uVar11,extraout_r1);
  FUN_0801a9f4(auStack_40,0,0x13);
  FUN_0801a9f4(auStack_54,0,0x13);
  FUN_0801a9f4(acStack_68,0,0x13);
  FUN_0801a9f4(local_7c,0,0x13);
  FUN_0801a9f4(local_90,0,0x13);
  pcVar17 = acStack_ce + 2;
  FUN_0801ac7e(auStack_40,auStack_a4);
  FUN_0801a9f4(pcVar17,0,10);
  pcVar19 = DAT_0800a1e0;
  if (*DAT_0800a1e0 != '\0') {
    if (*DAT_0800a1e0 == 'D') {
      FUN_0801acca(pcVar17,DAT_0800a1e0,9);
    }
    else {
      uVar12 = FUN_080000d4(DAT_0800a1e0);
      if (2 < uVar12) {
        FUN_0801acb8(pcVar17,pcVar19,uVar12 - 2);
        pcVar17[uVar12 - 2] = '\0';
      }
    }
  }
  FUN_0801ac7e(auStack_54,auStack_a4);
  FUN_0801a9f4(local_d8,0,9);
  pbVar3 = DAT_0800a1e8;
  cVar8 = *DAT_0800a1e4;
  if (cVar8 == '\x03') {
    FUN_0800837c(local_d8,9,DAT_0800a1ec,*DAT_0800a1e8 + 1);
    piVar26 = DAT_0800a1fc;
    uVar11 = DAT_0800a1f4;
    if ((*(byte *)(DAT_0800a1f0 + 1) & 10) == 10) {
LAB_0800a13a:
      pcVar19 = DAT_0800a1f8;
      FUN_0800837c(acStack_68,0x13,uVar11,local_d8,DAT_0800a1f8);
    }
    else {
      FUN_0800837c(acStack_68,0x13,DAT_0800a200,local_d8,*DAT_0800a1fc + (uint)*pbVar3 * 0x18);
      pcVar19 = (char *)(*piVar26 + (uint)*pbVar3 * 0x18);
    }
LAB_0800a17c:
    pcVar17 = local_7c;
LAB_0800a21a:
    FUN_08002b08(pcVar17,0x13,pcVar19);
  }
  else {
    if (cVar8 == '\x01') {
      iVar14 = FUN_08005198(param_1);
      if ((iVar14 == DAT_0800a204) ||
         (FUN_080047b0(iVar14,acStack_2c), 0x13 < (byte)acStack_2c[1] - 1)) {
        FUN_08002b08(local_d8,9,DAT_0800a210);
      }
      else {
        FUN_0800837c(local_d8,9,DAT_0800a208);
      }
      uVar11 = DAT_0800a20c;
      if (*DAT_0800a1f8 != '\0') goto LAB_0800a13a;
      pcVar19 = local_d8;
      pcVar17 = acStack_68;
      goto LAB_0800a21a;
    }
    uVar11 = DAT_0800a924;
    if (cVar8 == '\x02') {
      uVar11 = DAT_0800a928;
    }
    FUN_08002b08(local_d8,9,uVar11);
    if ((uint)(*DAT_0800a910 + DAT_0800a918) <= DAT_0800a914) {
      FUN_080085c0(*DAT_0800a910,acStack_2c,0x10);
      FUN_08002b08(acStack_68,0x13,acStack_2c);
      pcVar19 = acStack_2c;
      goto LAB_0800a17c;
    }
  }
  puVar4 = DAT_0800a5a0;
  local_90[0] = 0;
  uVar11 = FUN_08000134(*DAT_0800a5a0,1000);
  if (*DAT_0800a5a4 == 0) {
    iVar14 = FUN_080089c8(local_90,DAT_0800a92c,uVar11);
  }
  else {
    iVar14 = FUN_080089c8(local_90,DAT_0800a5b0,uVar11,
                          *(undefined4 *)((uint)*DAT_0800a5a8 * 4 + DAT_0800a5ac));
  }
  puVar5 = DAT_0800a5b4;
  uVar12 = (uint)*DAT_0800a5b4;
  if (uVar12 != 0) {
    puVar23 = local_90 + iVar14;
    if (DAT_0800a5b8 < uVar12) {
      FUN_0801ac7e(puVar23,DAT_0800a930);
    }
    else {
      uVar10 = FUN_08000134(uVar12,1000);
      FUN_080089c8(puVar23,DAT_0800a5bc,uVar10);
    }
  }
  uVar11 = FUN_08000134(*puVar4,1000);
  iVar14 = FUN_0800837c(acStack_2c,0x14,DAT_0800a5c0,uVar11);
  uVar12 = (uint)*puVar5;
  if ((uVar12 != 0) && (iVar14 - 1U < 0x13)) {
    if (DAT_0800a5b8 < uVar12) {
      FUN_08002b08(acStack_2c + iVar14,0x14 - iVar14,DAT_0800a934);
    }
    else {
      uVar10 = FUN_08000134(uVar12,1000);
      FUN_0800837c(acStack_2c + iVar14,0x14 - iVar14,DAT_0800a5c4,uVar10);
    }
  }
  if (*DAT_0800a5a4 == 0) {
    FUN_08002b08(auStack_b4,0x10,DAT_0800a938);
  }
  else {
    FUN_0800837c(auStack_b4,0x10,DAT_0800a5c8,
                 *(undefined4 *)((uint)*DAT_0800a5a8 * 4 + DAT_0800a5ac));
  }
  uVar11 = DAT_0800a5d8;
  iVar14 = DAT_0800a5d4;
  if (*DAT_0800a5cc == '\x02') {
    cVar8 = *DAT_0800a5d0;
    uVar13 = DAT_0800a93c;
    if ((cVar8 == '\x01') || (uVar13 = DAT_0800a940, cVar8 == '\x02')) {
LAB_0800a310:
      FUN_080031a0(uVar13,0x14,0);
    }
    else if ((cVar8 == '\0') && (*(short *)(DAT_0800a5d4 + 8) != 0x32)) {
      FUN_080089c8(DAT_0800a5d8,DAT_0800a5dc);
      uVar13 = uVar11;
      goto LAB_0800a310;
    }
    FUN_0800a034();
    FUN_080031a0((uint)*(byte *)(iVar14 + 0x10) * 4 + DAT_0800a5e0,0x31,2);
    uVar13 = DAT_0800a5e4;
    uVar12 = (uint)*(byte *)(iVar14 + 0xb);
    pcVar17 = DAT_0800a944;
    if ((uVar12 < 10) && (pcVar17 = *(char **)(uVar12 * 4 + DAT_0800a5e8), uVar12 < 5)) {
      FUN_0801acca(acStack_c1 + 1,pcVar17,9);
      local_b7 = 0;
      iVar14 = FUN_080000d4(acStack_c1 + 1);
      if ((iVar14 != 0) && (acStack_c1[iVar14] == 'k')) {
        acStack_c1[iVar14] = '\0';
      }
      pcVar17 = acStack_c1 + 1;
    }
    FUN_080089c8(uVar11,uVar13,pcVar17);
    FUN_0800174c(uVar11,10,0x1e,0,0);
    FUN_0800374c(acStack_c1 + 1);
    FUN_080089c8(uVar11,DAT_0800a5ec,acStack_c1 + 1);
    FUN_0800174c(uVar11,10,0x27,0,0);
    psVar6 = DAT_0800a5f4;
    if ((int)((uint)*(byte *)(DAT_0800a5f0 + 1) << 0x1c) < 0) {
      FUN_0800846c(uVar11,0x30,(int)*DAT_0800a5f4,*(undefined4 *)(DAT_0800a5f4 + 4));
      cVar8 = FUN_080000d4(uVar11);
      cVar16 = '\0';
      if ((byte)(cVar8 * '\a') < 0x5b) {
        cVar16 = cVar8 * -7 + '\\';
      }
      FUN_080031a0(uVar11,cVar16,0);
    }
    FUN_0800a000();
    FUN_08003f98();
    uVar12 = FUN_080000d4(auStack_40);
    uVar27 = (uVar12 & 0x1f) * 8;
    uVar24 = (uVar12 & 0x1f) * -4 + 0x58 & 0xff;
    if ((0x7f < uVar24 + uVar27) && (uVar24 = 0, uVar27 < 0x7f)) {
      uVar24 = (uVar12 & 0x1f) * -8 + 0x7f & 0xff;
    }
    FUN_0800150c(auStack_40,uVar24,0,2,8);
    if (local_d8[0] != '\0') {
      iVar14 = FUN_080000d4(local_d8);
      FUN_08003108(local_d8,0x4f - (uint)((iVar14 * 6 & 0xffU) == 0x30),0,1);
    }
    pcVar17 = DAT_0800a5f8;
    if (*DAT_0800a5f8 != '\0') {
      iVar14 = FUN_080000d4(DAT_0800a5f8);
      uVar12 = iVar14 * 7 & 0xff;
      iVar14 = 0x7e;
      if ((0x78 - uVar12 & 0xff) + uVar12 < 0x80) {
        iVar14 = 0x77;
      }
      FUN_08003108(pcVar17,iVar14 - uVar12 & 0xff,0,5);
    }
    if (local_7c[0] != '\0') {
      iVar14 = FUN_080000d4(local_7c);
      uVar12 = iVar14 * 7 & 0xff;
      uVar27 = 0;
      if (uVar12 < 0x77) {
        iVar14 = 0x7e;
        if ((0x78 - uVar12 & 0xff) + uVar12 < 0x80) {
          iVar14 = 0x77;
        }
        uVar27 = iVar14 - uVar12 & 0xff;
      }
      FUN_08003108(local_7c,uVar27,0,4);
    }
    iVar20 = DAT_0800a610;
    iVar14 = DAT_0800a60c;
    local_e4 = (uint)(ushort)psVar6[7];
    if ((*DAT_0800a5fc == '\x03') && (iVar21 = *DAT_0800a600, iVar21 != 0)) {
      bVar9 = *DAT_0800a604;
      if (*DAT_0800a608 == '\0') {
        piVar26 = (int *)(iVar21 + 0xc);
        iVar28 = 0;
        for (uVar12 = 0; iVar7 = DAT_0800a610, iVar15 = DAT_0800a5d4, (uVar12 & 0xff) < (uint)bVar9;
            uVar12 = uVar12 + 1) {
          if ((*(char *)(iVar14 + uVar12) != '\0') &&
             (*(short *)((uint)*(byte *)(piVar26 + 2) * 2 + iVar20) != 0)) {
            iVar15 = FUN_08000134(piVar26[1] - *piVar26);
            iVar28 = iVar28 + iVar15;
          }
          piVar26 = piVar26 + 6;
        }
        uVar12 = 0;
        local_e4 = local_e4 + iVar28;
        uVar1 = *DAT_0800a614;
        for (uVar27 = 0; uVar27 < uVar1; uVar27 = uVar27 + 1 & 0xff) {
          if ((*(char *)(iVar15 + uVar27 + 0x2c) != '\0') &&
             (iVar14 = iVar21 + uVar27 * 0x18,
             *(short *)((uint)*(byte *)(iVar14 + 0x14) * 2 + iVar7) != 0)) {
            iVar14 = FUN_08000134(*(int *)(iVar14 + 0x10) - *(int *)(iVar14 + 0xc));
            uVar12 = uVar12 + iVar14;
          }
        }
        goto LAB_0800a4d6;
      }
      uVar12 = 1;
      iVar21 = iVar21 + (uint)bVar9 * 0x18;
      if (*(short *)((uint)*(byte *)(iVar21 + 0x14) * 2 + DAT_0800a948) != 0) {
        uVar12 = FUN_08000134(*(int *)(iVar21 + 0x10) - *(int *)(iVar21 + 0xc));
        goto LAB_0800a4d6;
      }
    }
    else {
      uVar12 = FUN_080027d4();
LAB_0800a4d6:
      if (uVar12 == 0) {
        uVar12 = 1;
      }
    }
    uVar27 = uVar12;
    if (local_e4 < uVar12) {
      uVar27 = local_e4;
    }
    bVar9 = FUN_08000134(uVar27 * 0x23,uVar12);
    iVar14 = 0;
    do {
      iVar20 = iVar14;
      bVar2 = (byte)(1 << (iVar20 + 0xbU & 7));
      iVar14 = ((iVar20 + 0xbU & 0xff) >> 3) * 0x80 + DAT_0800a618;
      cVar8 = '\0';
      do {
        bVar22 = ~bVar2 & *(byte *)(iVar14 + 2);
        if ((int)(0x23 - (uint)bVar9) <= iVar20) {
          bVar22 = bVar2 | *(byte *)(iVar14 + 2);
        }
        cVar8 = cVar8 + '\x01';
        *(byte *)(iVar14 + 2) = bVar22;
        iVar14 = iVar14 + 1;
      } while (cVar8 != '\x04');
      iVar14 = iVar20 + 1;
    } while (iVar20 + 1 != 0x23);
    FUN_0800174c(auStack_b4,10,iVar20 + -0xd,0,0);
    FUN_0800174c(acStack_2c,10,0xc,0,0);
    FUN_080016ac(0x31,0x18,0x7d,0x25);
    FUN_080016ac(2,0x38,0x7d,0x3e);
    FUN_08001a30(DAT_0800a61c,9);
  }
  if (*DAT_0800a5cc != '\x01') goto LAB_0800a730;
  iVar14 = FUN_080000d4(auStack_54);
  uVar27 = iVar14 * 7 & 0xff;
  iVar14 = FUN_080000d4(acStack_ce + 2);
  uVar12 = uVar27;
  if (acStack_ce[2] == '\0') {
LAB_0800a624:
    uVar24 = 0x43 - (uVar12 >> 1) & 0xff;
    if (0x7f < uVar24 + uVar12) {
      uVar25 = 0;
      uVar24 = 0;
      if (0x7e < uVar12) goto LAB_0800a642;
      uVar24 = 0x7f - uVar12 & 0xff;
    }
    uVar25 = uVar24 - 1 & 0xff;
  }
  else {
    uVar25 = 0;
    uVar12 = uVar27 + iVar14 * 7 + 5 & 0xff;
    uVar24 = uVar25;
    if (uVar12 < 0x86) goto LAB_0800a624;
  }
LAB_0800a642:
  FUN_08003108(auStack_54,uVar25,0);
  if (acStack_ce[2] != '\0') {
    FUN_08003108(acStack_ce + 2,uVar24 + uVar27 + 4 & 0xff,0);
  }
  if (local_d8[0] != '\0') {
    FUN_08003108(local_d8,7,0,1);
  }
  if (local_7c[0] != '\0') {
    iVar14 = FUN_080000d4(local_7c);
    uVar12 = iVar14 * 7 & 0xff;
    uVar27 = 0;
    if (uVar12 < 0x78) {
      iVar14 = 0x7e;
      if ((0x79 - uVar12 & 0xff) + uVar12 < 0x80) {
        iVar14 = 0x78;
      }
      uVar27 = iVar14 - uVar12 & 0xff;
    }
    FUN_08003108(local_7c,uVar27,0,1);
  }
  FUN_080015c4(acStack_2c,0xd,0x11,0,1);
  cVar8 = FUN_080000d4(auStack_b4);
  FUN_080015c4(auStack_b4,cVar8 * -4 + 's',0x11,0,1);
  if ((int)((uint)*(byte *)(DAT_0800a8f4 + 1) << 0x1c) < 0) {
    FUN_0800846c(acStack_c1 + 1,0xc,(int)*DAT_0800a8f8,*(undefined4 *)(DAT_0800a8f8 + 4));
    bVar9 = FUN_080000d4(acStack_c1 + 1);
    FUN_080015c4(acStack_c1 + 1,(bVar9 & 0x3f) * -2 + '@',0x11,0,1);
  }
  FUN_08001a30(DAT_0800a8fc,9);
  FUN_0800174c(DAT_0800a900,0x79,0x11,0,0);
  FUN_0800174c(DAT_0800a904,4,0x11,0,0);
LAB_0800a730:
  pcVar17 = DAT_0800a908;
  if (*DAT_0800a908 == '\x04') {
    return;
  }
  if ((*DAT_0800a908 == '\x02') && (*DAT_0800a90c == '\x01')) {
    if (DAT_0800a914 < (uint)(*DAT_0800a910 + DAT_0800a918)) {
      return;
    }
    FUN_080085c0(*DAT_0800a910,auStack_a4,0x12);
    uVar18 = *DAT_0800a91c;
  }
  else {
    uVar12 = *DAT_0800a94c;
    if (uVar12 == 0) {
      return;
    }
    if (uVar12 < *DAT_0800a950) {
      return;
    }
    if (*DAT_0800a954 < uVar12) {
      return;
    }
    FUN_080085c0(uVar12,auStack_a4,0x12);
    uVar18 = *DAT_0800a91c;
    if (*pcVar17 != '\x02') {
      FUN_0800174c(auStack_a4,*DAT_0800a920,uVar18,0,0);
      return;
    }
  }
  FUN_080015c4(auStack_a4,*DAT_0800a920,uVar18,0,0);
  return;
}


