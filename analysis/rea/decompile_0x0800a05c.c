
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0800a05c(int param_1)

{
  byte bVar1;
  char cVar2;
  byte bVar3;
  undefined2 uVar4;
  undefined4 uVar5;
  uint uVar6;
  int iVar7;
  int iVar8;
  char cVar9;
  undefined4 extraout_r1;
  char *pcVar10;
  byte *pbVar11;
  byte bVar12;
  undefined1 *puVar13;
  uint uVar14;
  uint uVar15;
  int *piVar16;
  uint uVar17;
  int iVar18;
  uint local_e4;
  byte local_d8 [10];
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
  byte abStack_2c [24];
  
  iVar7 = param_1;
  if (0x7ad5500 < param_1 - 1200000U) {
    iVar7 = _DAT_20000590;
  }
  _DAT_20000590 = iVar7;
  iVar7 = _DAT_20000590;
  uVar5 = FUN_08000134(_DAT_20000590,100000);
  FUN_08000240(iVar7,100000);
  FUN_0800837c(auStack_a4,0x12,0x801d8f3,uVar5,extraout_r1);
  FUN_0801a9f4(auStack_40,0,0x13);
  FUN_0801a9f4(auStack_54,0,0x13);
  FUN_0801a9f4(acStack_68,0,0x13);
  FUN_0801a9f4(local_7c,0,0x13);
  FUN_0801a9f4(local_90,0,0x13);
  pcVar10 = acStack_ce + 2;
  FUN_0801ac7e(auStack_40,auStack_a4);
  FUN_0801a9f4(pcVar10,0,10);
  if (DAT_20000649 != '\0') {
    if (DAT_20000649 == 'D') {
      FUN_0801acca(pcVar10,&DAT_20000649,9);
    }
    else {
      uVar6 = FUN_080000d4(&DAT_20000649);
      if (2 < uVar6) {
        FUN_0801acb8(pcVar10,&DAT_20000649,uVar6 - 2);
        pcVar10[uVar6 - 2] = '\0';
      }
    }
  }
  FUN_0801ac7e(auStack_54,auStack_a4);
  FUN_0801a9f4(local_d8,0,9);
  if (DAT_2000087c == '\x03') {
    FUN_0800837c(local_d8,9,0x801d946,DAT_20000832 + 1);
    if ((DAT_2000003d & 10) == 10) {
      uVar5 = 0x801d94d;
LAB_0800a13a:
      FUN_0800837c(acStack_68,0x13,uVar5,local_d8,&DAT_200005b0);
      pbVar11 = &DAT_200005b0;
    }
    else {
      FUN_0800837c(acStack_68,0x13,0x801d686,local_d8,_DAT_20000838 + (uint)DAT_20000832 * 0x18);
      pbVar11 = (byte *)(_DAT_20000838 + (uint)DAT_20000832 * 0x18);
    }
LAB_0800a17c:
    pcVar10 = local_7c;
LAB_0800a21a:
    FUN_08002b08(pcVar10,0x13,pbVar11);
  }
  else {
    if (DAT_2000087c == '\x01') {
      iVar7 = FUN_08005198(iVar7);
      if ((iVar7 == 0xffff) || (FUN_080047b0(iVar7,abStack_2c), 0x13 < abStack_2c[1] - 1)) {
        FUN_08002b08(local_d8,9,0x801d95c);
      }
      else {
        FUN_0800837c(local_d8,9,0x801d955);
      }
      if (DAT_200005b0 != '\0') {
        uVar5 = 0x801d960;
        goto LAB_0800a13a;
      }
      pbVar11 = local_d8;
      pcVar10 = acStack_68;
      goto LAB_0800a21a;
    }
    uVar5 = 0x801d941;
    if (DAT_2000087c == '\x02') {
      uVar5 = 0x801df55;
    }
    FUN_08002b08(local_d8,9,uVar5);
    if (_DAT_20000860 - 1200000U < 0x7ad5501) {
      FUN_080085c0(_DAT_20000860,abStack_2c,0x10);
      FUN_08002b08(acStack_68,0x13,abStack_2c);
      pbVar11 = abStack_2c;
      goto LAB_0800a17c;
    }
  }
  local_90[0] = 0;
  uVar5 = FUN_08000134(_DAT_20000794,1000);
  if (_DAT_2000058e == 0) {
    iVar7 = FUN_080089c8(local_90,0x801d96e,uVar5);
  }
  else {
    iVar7 = FUN_080089c8(local_90,0x801d966,uVar5,
                         *(undefined4 *)((uint)DAT_20000753 * 4 + 0x801e228));
  }
  if (_DAT_20000598 != 0) {
    puVar13 = local_90 + iVar7;
    if (_DAT_20000598 < 61000) {
      uVar4 = FUN_08000134(_DAT_20000598,1000);
      FUN_080089c8(puVar13,0x801d935,uVar4);
    }
    else {
      FUN_0801ac7e(puVar13,0x801d973);
    }
  }
  uVar5 = FUN_08000134(_DAT_20000794,1000);
  iVar7 = FUN_0800837c(abStack_2c,0x14,0x801d97a,uVar5);
  if ((_DAT_20000598 != 0) && (iVar7 - 1U < 0x13)) {
    if (_DAT_20000598 < 61000) {
      uVar4 = FUN_08000134(_DAT_20000598,1000);
      FUN_0800837c(abStack_2c + iVar7,0x14 - iVar7,0x801d980,uVar4);
    }
    else {
      FUN_08002b08(abStack_2c + iVar7,0x14 - iVar7,0x801d984);
    }
  }
  if (_DAT_2000058e == 0) {
    FUN_08002b08(auStack_b4,0x10,0x801d990);
  }
  else {
    FUN_0800837c(auStack_b4,0x10,0x801d989,*(undefined4 *)((uint)DAT_20000753 * 4 + 0x801e228));
  }
  if (DAT_2000002e == '\x02') {
    if (DAT_20000864 == '\x01') {
      uVar5 = 0x801d99c;
LAB_0800a310:
      FUN_080031a0(uVar5,0x14,0);
    }
    else {
      if (DAT_20000864 == '\x02') {
        uVar5 = 0x801d774;
        goto LAB_0800a310;
      }
      if ((DAT_20000864 == '\0') && (_DAT_20000048 != 0x32)) {
        FUN_080089c8(0x20000656,0x801d998);
        uVar5 = 0x20000656;
        goto LAB_0800a310;
      }
    }
    FUN_0800a034();
    FUN_080031a0((uint)DAT_20000050 * 4 + 0x801ea29,0x31,2);
    uVar6 = (uint)DAT_2000004b;
    if (uVar6 < 10) {
      pcVar10 = *(char **)(uVar6 * 4 + 0x801e2b4);
      if (uVar6 < 5) {
        FUN_0801acca(acStack_c1 + 1,pcVar10,9);
        local_b7 = 0;
        iVar7 = FUN_080000d4(acStack_c1 + 1);
        if ((iVar7 != 0) && (acStack_c1[iVar7] == 'k')) {
          acStack_c1[iVar7] = '\0';
        }
        pcVar10 = acStack_c1 + 1;
      }
    }
    else {
      pcVar10 = (char *)0x801d7a5;
    }
    FUN_080089c8(0x20000656,0x801d99f,pcVar10);
    FUN_0800174c(0x20000656,10,0x1e,0,0);
    FUN_0800374c(acStack_c1 + 1);
    FUN_080089c8(0x20000656,0x801d9a5,acStack_c1 + 1);
    FUN_0800174c(0x20000656,10,0x27,0,0);
    if ((int)((uint)DAT_2000003d << 0x1c) < 0) {
      FUN_0800846c(0x20000656,0x30,(int)_DAT_2000086c,_DAT_20000874);
      cVar2 = FUN_080000d4(0x20000656);
      cVar9 = '\0';
      if ((byte)(cVar2 * '\a') < 0x5b) {
        cVar9 = cVar2 * -7 + '\\';
      }
      FUN_080031a0(0x20000656,cVar9,0);
    }
    FUN_0800a000();
    FUN_08003f98();
    uVar6 = FUN_080000d4(auStack_40);
    uVar17 = (uVar6 & 0x1f) * 8;
    uVar14 = (uVar6 & 0x1f) * -4 + 0x58 & 0xff;
    if ((0x7f < uVar14 + uVar17) && (uVar14 = 0, uVar17 < 0x7f)) {
      uVar14 = (uVar6 & 0x1f) * -8 + 0x7f & 0xff;
    }
    FUN_0800150c(auStack_40,uVar14,0,2,8);
    if (local_d8[0] != 0) {
      iVar7 = FUN_080000d4(local_d8);
      FUN_08003108(local_d8,0x4f - (uint)((iVar7 * 6 & 0xffU) == 0x30),0,1);
    }
    if (DAT_20000649 != '\0') {
      iVar7 = FUN_080000d4(&DAT_20000649);
      uVar6 = iVar7 * 7 & 0xff;
      iVar7 = 0x7e;
      if ((0x78 - uVar6 & 0xff) + uVar6 < 0x80) {
        iVar7 = 0x77;
      }
      FUN_08003108(&DAT_20000649,iVar7 - uVar6 & 0xff,0,5);
    }
    if (local_7c[0] != '\0') {
      iVar7 = FUN_080000d4(local_7c);
      uVar6 = iVar7 * 7 & 0xff;
      uVar17 = 0;
      if (uVar6 < 0x77) {
        iVar7 = 0x7e;
        if ((0x78 - uVar6 & 0xff) + uVar6 < 0x80) {
          iVar7 = 0x77;
        }
        uVar17 = iVar7 - uVar6 & 0xff;
      }
      FUN_08003108(local_7c,uVar17,0,4);
    }
    iVar7 = _DAT_20000838;
    local_e4 = (uint)_DAT_2000087a;
    if ((DAT_2000087c == '\x03') && (_DAT_20000838 != 0)) {
      uVar17 = (uint)DAT_20000832;
      if (DAT_20000834 == '\0') {
        piVar16 = (int *)(_DAT_20000838 + 0xc);
        iVar18 = 0;
        for (uVar6 = 0; (uVar6 & 0xff) < uVar17; uVar6 = uVar6 + 1) {
          if (((&DAT_2000006c)[uVar6] != '\0') &&
             (*(short *)(&DAT_0801eb08 + (uint)*(byte *)(piVar16 + 2) * 2) != 0)) {
            iVar8 = FUN_08000134(piVar16[1] - *piVar16);
            iVar18 = iVar18 + iVar8;
          }
          piVar16 = piVar16 + 6;
        }
        uVar6 = 0;
        local_e4 = local_e4 + iVar18;
        uVar17 = (uint)_DAT_20000836;
        for (uVar14 = 0; uVar14 < uVar17; uVar14 = uVar14 + 1 & 0xff) {
          if (((&DAT_2000006c)[uVar14] != '\0') &&
             (iVar18 = iVar7 + uVar14 * 0x18,
             *(short *)(&DAT_0801eb08 + (uint)*(byte *)(iVar18 + 0x14) * 2) != 0)) {
            iVar18 = FUN_08000134(*(int *)(iVar18 + 0x10) - *(int *)(iVar18 + 0xc));
            uVar6 = uVar6 + iVar18;
          }
        }
        goto LAB_0800a4d6;
      }
      uVar6 = 1;
      iVar7 = _DAT_20000838 + uVar17 * 0x18;
      if (*(short *)(&DAT_0801eb08 + (uint)*(byte *)(iVar7 + 0x14) * 2) != 0) {
        uVar6 = FUN_08000134(*(int *)(iVar7 + 0x10) - *(int *)(iVar7 + 0xc));
        goto LAB_0800a4d6;
      }
    }
    else {
      uVar6 = FUN_080027d4();
LAB_0800a4d6:
      if (uVar6 == 0) {
        uVar6 = 1;
      }
    }
    uVar17 = uVar6;
    if (local_e4 < uVar6) {
      uVar17 = local_e4;
    }
    bVar3 = FUN_08000134(uVar17 * 0x23,uVar6);
    iVar7 = 0;
    do {
      iVar18 = iVar7;
      bVar1 = (byte)(1 << (iVar18 + 0xbU & 7));
      iVar7 = ((iVar18 + 0xbU & 0xff) >> 3) * 0x80 + 0x200011bc;
      cVar2 = '\0';
      do {
        bVar12 = ~bVar1 & *(byte *)(iVar7 + 2);
        if ((int)(0x23 - (uint)bVar3) <= iVar18) {
          bVar12 = bVar1 | *(byte *)(iVar7 + 2);
        }
        cVar2 = cVar2 + '\x01';
        *(byte *)(iVar7 + 2) = bVar12;
        iVar7 = iVar7 + 1;
      } while (cVar2 != '\x04');
      iVar7 = iVar18 + 1;
    } while (iVar18 + 1 != 0x23);
    FUN_0800174c(auStack_b4,10,iVar18 + -0xd,0,0);
    FUN_0800174c(abStack_2c,10,0xc,0,0);
    FUN_080016ac(0x31,0x18,0x7d,0x25);
    FUN_080016ac(2,0x38,0x7d,0x3e);
    FUN_08001a30(0x801e1ae,9);
  }
  if (DAT_2000002e != '\x01') goto LAB_0800a730;
  iVar7 = FUN_080000d4(auStack_54);
  uVar17 = iVar7 * 7 & 0xff;
  iVar7 = FUN_080000d4(acStack_ce + 2);
  uVar6 = uVar17;
  if (acStack_ce[2] == '\0') {
LAB_0800a624:
    uVar14 = 0x43 - (uVar6 >> 1) & 0xff;
    if (0x7f < uVar14 + uVar6) {
      uVar15 = 0;
      uVar14 = 0;
      if (0x7e < uVar6) goto LAB_0800a642;
      uVar14 = 0x7f - uVar6 & 0xff;
    }
    uVar15 = uVar14 - 1 & 0xff;
  }
  else {
    uVar15 = 0;
    uVar6 = uVar17 + iVar7 * 7 + 5 & 0xff;
    uVar14 = uVar15;
    if (uVar6 < 0x86) goto LAB_0800a624;
  }
LAB_0800a642:
  FUN_08003108(auStack_54,uVar15,0);
  if (acStack_ce[2] != '\0') {
    FUN_08003108(acStack_ce + 2,uVar14 + uVar17 + 4 & 0xff,0);
  }
  if (local_d8[0] != 0) {
    FUN_08003108(local_d8,7,0,1);
  }
  if (local_7c[0] != '\0') {
    iVar7 = FUN_080000d4(local_7c);
    uVar6 = iVar7 * 7 & 0xff;
    uVar17 = 0;
    if (uVar6 < 0x78) {
      iVar7 = 0x7e;
      if ((0x79 - uVar6 & 0xff) + uVar6 < 0x80) {
        iVar7 = 0x78;
      }
      uVar17 = iVar7 - uVar6 & 0xff;
    }
    FUN_08003108(local_7c,uVar17,0,1);
  }
  FUN_080015c4(abStack_2c,0xd,0x11,0,1);
  cVar2 = FUN_080000d4(auStack_b4);
  FUN_080015c4(auStack_b4,cVar2 * -4 + 's',0x11,0,1);
  if ((int)((uint)DAT_2000003d << 0x1c) < 0) {
    FUN_0800846c(acStack_c1 + 1,0xc,(int)_DAT_2000086c,_DAT_20000874);
    bVar3 = FUN_080000d4(acStack_c1 + 1);
    FUN_080015c4(acStack_c1 + 1,(bVar3 & 0x3f) * -2 + '@',0x11,0,1);
  }
  FUN_08001a30(0x801e18a,9);
  FUN_0800174c(0x801d5dd,0x79,0x11,0,0);
  FUN_0800174c(0x801daab,4,0x11,0,0);
LAB_0800a730:
  if (DAT_2000002e == '\x04') {
    return;
  }
  if ((DAT_2000002e == '\x02') && (DAT_2000087c == '\x01')) {
    if (0x7ad5500 < _DAT_20000860 - 1200000U) {
      return;
    }
    FUN_080085c0(_DAT_20000860,auStack_a4,0x12);
  }
  else {
    if (_DAT_200005ac == 0) {
      return;
    }
    if (_DAT_200005ac < _DAT_20000038) {
      return;
    }
    if (_DAT_20000034 < _DAT_200005ac) {
      return;
    }
    FUN_080085c0(_DAT_200005ac,auStack_a4,0x12);
    if (DAT_2000002e != '\x02') {
      FUN_0800174c(auStack_a4,DAT_20000007,DAT_20000006,0,0);
      return;
    }
  }
  FUN_080015c4(auStack_a4,DAT_20000007,DAT_20000006,0,0);
  return;
}

