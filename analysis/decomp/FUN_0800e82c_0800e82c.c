
void FUN_0800e82c(uint param_1)

{
  byte bVar1;
  undefined2 uVar2;
  int iVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  char *pcVar6;
  byte *pbVar7;
  undefined4 *puVar8;
  char *pcVar9;
  byte extraout_r1;
  byte extraout_r1_00;
  undefined2 extraout_r1_01;
  undefined2 extraout_r1_02;
  undefined2 extraout_r1_03;
  undefined2 extraout_r1_04;
  undefined4 extraout_r1_05;
  undefined4 extraout_r1_06;
  undefined4 extraout_r1_07;
  undefined4 extraout_r1_08;
  undefined4 extraout_r1_09;
  uint uVar10;
  undefined4 uVar11;
  uint uVar12;
  char extraout_r3;
  uint uVar13;
  int iVar14;
  undefined1 *puVar15;
  char cVar16;
  ushort *unaff_r4;
  int iVar17;
  undefined1 *puVar18;
  int iVar19;
  uint uVar20;
  int *piVar21;
  uint unaff_r7;
  char cVar22;
  uint uStack00000010;
  uint uStack00000014;
  uint uStack00000018;
  char *pcStack00000024;
  byte *pbStack00000028;
  char in_stack_00000040;
  undefined4 in_stack_00000044;
  undefined4 in_stack_00000058;
  ushort uStack0000005c;
  undefined1 uStack0000005f;
  undefined4 in_stack_00000060;
  
  pbStack00000028 = DAT_0800eb50;
  piVar21 = DAT_0800eb54;
  uStack00000010 = param_1;
  do {
    iVar3 = FUN_08001ac0();
    uStack00000014 = 0;
    if (iVar3 == 0) {
      uStack00000014 = uStack00000010 << 2;
    }
    uVar13 = (uint)*(byte *)(DAT_0800eb58 + 0xd);
    iVar14 = uStack00000014 * 0x80 + DAT_0800eb5c;
    if (iVar3 == 0) {
      if (unaff_r7 != uStack00000010) goto LAB_0800e958;
      uVar11 = DAT_0800ebb4;
      if (uVar13 == unaff_r7) goto LAB_0800e994;
LAB_0800ea8e:
      FUN_0801acb8(iVar14 + 2,uVar11,6);
LAB_0800ea94:
      uStack00000018 = *(uint *)piVar21[4];
      cVar22 = (char)uStack00000014;
      if (*DAT_0800eb64 == '\x01') {
        cVar22 = unaff_r7 == uStack00000010;
      }
      else {
        iVar3 = FUN_080010c4();
        if (iVar3 == 0) {
          iVar3 = FUN_08001ac0();
          if ((iVar3 == 0) && (*DAT_0800ecdc == uStack00000010)) {
            uVar11 = 0x21;
            if (uStack00000010 == 0) {
              uVar11 = 1;
            }
            FUN_080015c4(DAT_0800ece0,10,uVar11,0);
          }
          if (*DAT_0800ece4 == '\x01') {
            *DAT_0800ece4 = '\x02';
          }
          cVar22 = -1;
          pcVar6 = DAT_0800ece8;
LAB_0800eb3c:
          *pcVar6 = cVar22;
        }
        else {
          if ((*(byte *)(DAT_0800eb58 + 0xc) == uStack00000010) && (*pbStack00000028 == 0)) {
            *DAT_0800eb78 = '\x01';
            *DAT_0800eb7c = 0;
            pcVar6 = DAT_0800ebc8;
            goto LAB_0800eb3c;
          }
          if (*DAT_0800eb78 == '\x01') {
            cVar22 = '\x02';
            pcVar6 = DAT_0800eb78;
            goto LAB_0800eb3c;
          }
        }
        cVar22 = '\x02';
      }
      uVar20 = DAT_0800ebb8;
      uVar12 = (uint)*unaff_r4;
      if (DAT_0800ebb8 < uVar12) {
        if (uVar12 + DAT_0800ecf0 < 7) {
          pcVar6 = (char *)FUN_08004f7c(uStack00000018);
          if ((pcVar6 == (char *)0x0) || (*pcVar6 == '\0')) {
            pcVar6 = DAT_0800ecf4;
          }
          FUN_0801acca(&stack0x00000058,pcVar6,6);
          uVar11 = 0x29;
          _uStack0000005c = (uint3)uStack0000005c;
          if (uStack00000014 == 0) {
            uVar11 = 9;
          }
          FUN_0800174c(&stack0x00000058,4,uVar11,0);
        }
      }
      else {
        if ((*DAT_0800ebbc == '\0') || (*(byte *)(DAT_0800eb58 + 0xd) != uStack00000010)) {
          iVar3 = uVar12 + 1;
          uVar11 = DAT_0800ebc0;
        }
        else {
          iVar3 = FUN_08001a98();
          uVar11 = DAT_0800ecec;
        }
        FUN_080089c8(&stack0x00000040,uVar11,iVar3);
        FUN_08006998(&stack0x00000040,1,0,uStack00000014 + 1 & 0xff);
      }
      bVar1 = *pbStack00000028;
      uVar12 = (uint)bVar1;
      if (uVar12 == 0) {
        if (((*DAT_0800ecf8 != '\0') && ((uint)*unaff_r4 + DAT_0800ecf0 < 7)) &&
           (*(byte *)(DAT_0800ecfc + 0xd) == uStack00000010)) {
          uVar11 = FUN_08001a98();
          FUN_080089c8(&stack0x00000040,DAT_0800ed04,(DAT_0800ed00 < uStack00000018) + '\x03',uVar11
                      );
          uStack00000014 = uStack00000014 & 0xff;
          if (DAT_0800ed00 < uStack00000018) {
            FUN_0800150c(&stack0x00000040,0x20,0,uStack00000014);
          }
          else {
            FUN_08006998((int)&stack0x00000044 + 3,0x71,0,uStack00000014 + 1);
            in_stack_00000044._3_1_ = bVar1;
            FUN_08002e7c(&stack0x00000040,0x20,uStack00000014);
          }
          goto LAB_0800e866;
        }
        if ((*DAT_0800f048 == '\x01') && (unaff_r7 == uStack00000010)) {
          uStack00000018 = *(uint *)piVar21[5];
        }
        if (uVar20 < *unaff_r4) {
          FUN_08000240(uStack00000018,DAT_0800f2f0);
          uVar11 = FUN_08000134(uStack00000018,DAT_0800f2f0);
          FUN_080089c8(&stack0x00000040,DAT_0800f304,uVar11,extraout_r1_09);
          if (DAT_0800f2f8 < uStack00000018) {
LAB_0800f23a:
            cVar16 = '\x1e';
            uVar20 = uStack00000014 & 0xff;
LAB_0800f0fa:
            puVar18 = &stack0x00000040;
            goto LAB_0800eb0e;
          }
          if (((*DAT_0800f2fc == '\0') || (*DAT_0800f300 != '\0')) || (unaff_r7 != uStack00000010))
          {
            FUN_08003108((int)&stack0x00000044 + 3,0x70,0,(uStack00000014 & 0xff) + 1);
          }
LAB_0800f01e:
          uVar10 = uStack00000014 & 0xff;
          uVar11 = 0x1e;
LAB_0800f19e:
          in_stack_00000044._3_1_ = 0;
          FUN_08002e7c(&stack0x00000040,uVar11,uVar10);
        }
        else {
          pbVar7 = (byte *)FUN_080047d4();
          if (*pbVar7 < 0x80) {
            puVar18 = (undefined1 *)(uint)pbVar7[1];
            if ((undefined1 *)0x14 < puVar18) {
              puVar18 = (undefined1 *)0x0;
            }
            FUN_0801a9f4(&stack0x00000058,0,5);
            if (puVar18 == (undefined1 *)0x0) {
              if (-1 < (int)((uint)*pbVar7 << 0x1a)) {
                FUN_0801ac7e(&stack0x00000058,DAT_0800f088);
                goto LAB_0800ef80;
              }
              FUN_0801ac7e(&stack0x00000058,DAT_0800f04c);
              cVar16 = 'y';
            }
            else {
              uVar11 = DAT_0800f08c;
              puVar15 = puVar18;
              if (*(char *)(DAT_0800f050 + 0x1f) != '\x02') {
                iVar3 = FUN_080083d4(puVar18,&stack0x0000003c);
                uVar11 = DAT_0800f090;
                puVar15 = &stack0x0000003c;
                if (iVar3 != 0) {
                  FUN_0800837c(&stack0x00000058,5,DAT_0800f090,&stack0x0000003c);
                  cVar16 = 'q';
                  goto LAB_0800ed5e;
                }
              }
              FUN_0800837c(&stack0x00000058,5,uVar11,puVar15);
LAB_0800ef80:
              cVar16 = 'u';
            }
LAB_0800ed5e:
            if ((((int)((uint)*pbVar7 << 0x1a) < 0) && (puVar18 != (undefined1 *)0x0)) &&
               (iVar3 = FUN_080000d4(&stack0x00000058), iVar3 != 4)) {
              FUN_0801ac48(&stack0x00000058,DAT_0800f04c);
              cVar16 = cVar16 + -4;
            }
            uVar11 = 0x29;
            if (uStack00000014 == 0) {
              uVar11 = 9;
            }
            puVar8 = &stack0x00000058;
          }
          else {
            uVar11 = 0x29;
            if (uStack00000014 == 0) {
              uVar11 = 9;
            }
            cVar16 = 'z';
            puVar8 = DAT_0800f094;
          }
          FUN_0800174c(puVar8,cVar16,uVar11,0);
          uVar20 = (uint)*(byte *)(DAT_0800f050 + 0x1f);
          if (uVar20 == 1) {
            FUN_080089c8(&stack0x00000040,DAT_0800f0ac,*unaff_r4 + 1);
            uVar10 = uStack00000014 & 0xff;
LAB_0800f040:
            cVar16 = ' ';
            uVar20 = uVar10;
            goto LAB_0800f0fa;
          }
          if (uVar20 < 2) {
            FUN_08000240(uStack00000018,DAT_0800f098);
            uVar11 = FUN_08000134(uStack00000018,DAT_0800f098);
            FUN_080089c8(&stack0x00000040,DAT_0800f09c,uVar11,extraout_r1_07);
            if (DAT_0800f0a0 < uStack00000018) goto LAB_0800f23a;
            if (((*DAT_0800f0a4 == '\0') || (*DAT_0800f0a8 != '\0')) || (unaff_r7 != uStack00000010)
               ) {
              FUN_08006998((int)&stack0x00000044 + 3,0x70,0,(uStack00000014 & 0xff) + 1);
            }
            goto LAB_0800f01e;
          }
          if (uVar20 - 2 < 2) {
            FUN_08004f30(&stack0x00000040,*unaff_r4);
            if (in_stack_00000040 == '\0') {
              FUN_080089c8(&stack0x00000040,DAT_0800f2e4,*unaff_r4 + 1);
            }
            uVar20 = uStack00000014 & 0xff;
            if (*(char *)(DAT_0800f2e8 + 0x1f) == '\x02') {
              bVar1 = FUN_080000d4(&stack0x00000040);
              cVar16 = '\0';
              if ((byte)(bVar1 * '\b') < 0x70) {
                cVar16 = (bVar1 & 0x1f) * -8 + 'p';
              }
              goto LAB_0800f0fa;
            }
            iVar3 = FUN_08001ac0();
            if (iVar3 == 0) {
              if (unaff_r7 == uStack00000010) {
                FUN_08003108(&stack0x00000040,0x24,0,uVar20);
              }
              else {
                FUN_08006998(&stack0x00000040,0x24,0,uVar20);
              }
            }
            else {
              FUN_0800150c(&stack0x00000040,0x20,0,uVar20);
            }
            FUN_080089c8(&stack0x00000040,DAT_0800f2ec,*unaff_r4 + 1);
            iVar3 = uVar20 + 1;
            if (unaff_r7 == uStack00000010) {
              FUN_08003108(&stack0x00000040,1,0,iVar3);
            }
            else {
              FUN_08006998(&stack0x00000040,1,0,iVar3);
            }
            FUN_08000240(uStack00000018,DAT_0800f2f0);
            uVar11 = FUN_08000134(uStack00000018,DAT_0800f2f0);
            FUN_080089c8(&stack0x00000040,DAT_0800f2f4,uVar11,extraout_r1_08);
            iVar14 = FUN_08001ac0();
            if (iVar14 != 0) {
              uVar10 = uVar20 + 3;
              if (DAT_0800f2f8 < uStack00000018) goto LAB_0800f040;
              if (((*DAT_0800f2fc == '\0') || (*DAT_0800f300 != '\0')) ||
                 (unaff_r7 != uStack00000010)) {
                FUN_08006998((int)&stack0x00000044 + 3,0x71,0,uVar20 + 4 & 0xff);
              }
              uVar11 = 0x20;
              goto LAB_0800f19e;
            }
            FUN_08003108(&stack0x00000040,0x24,0,iVar3);
          }
        }
      }
      else {
        if (6 < uVar12) goto LAB_0800edac;
        uVar20 = uStack00000014 & 0xff;
        cVar16 = '\x1f';
        puVar18 = *(undefined1 **)(uVar12 * 4 + DAT_0800ebc4);
LAB_0800eb0e:
        FUN_0800150c(puVar18,cVar16,0,uVar20);
      }
LAB_0800edac:
      if (cVar22 == '\x01') {
        iVar3 = 0;
        if (*(char *)(*DAT_0800f308 + 0x34) == '\0') {
          cVar16 = *(char *)(*DAT_0800f308 + 0x28);
          iVar3 = 4;
          if ((cVar16 != '\x02') && (iVar3 = 6, cVar16 != '\x03')) {
            iVar3 = 2;
          }
        }
        iVar17 = uStack00000014 * 0x80 + DAT_0800f30c;
        iVar14 = iVar17 + 0x12;
        do {
          iVar19 = iVar14 + 3;
          FUN_0801a9f4(iVar14,0x3e,2);
          iVar14 = iVar19;
        } while (iVar17 + 0x15 + iVar3 * 3 != iVar19);
      }
      in_stack_00000040 = '\0';
      pcStack00000024 = DAT_0800f054;
      if (*(byte *)((int)piVar21 + 0x32) != 0) {
        pcStack00000024 = DAT_0800f054 + (uint)*(byte *)((int)piVar21 + 0x32) * 4;
      }
      if (uStack00000014 == 0) {
        iVar3 = 1;
      }
      else {
        iVar3 = 0x21;
      }
      iVar14 = iVar3 + 0x10;
      if (*DAT_0800f058 == '\0') {
        if (unaff_r7 == uStack00000010) {
          if (*pcRam0800f5b8 == '\0') {
            FUN_080089c8(&stack0x00000040,DAT_0800f5f0,*(undefined1 *)(DAT_0800f5ec + 0x17));
          }
          else {
            FUN_0801ac7e(&stack0x00000040,uRam0800f5bc);
          }
          FUN_080015c4(&stack0x00000040,4,iVar14,0);
        }
        if (*piVar21 != piVar21[2]) {
          in_stack_00000058 = *puRam0800f5c0;
          _uStack0000005c = puRam0800f5c0[1];
          in_stack_00000060 = puRam0800f5c0[2];
          FUN_08000240((char)piVar21[8],3,&stack0x00000064);
          if (extraout_r1_00 != 0) {
            FUN_080015c4((&stack0x00000058)[extraout_r1_00],0x15,iVar3,0);
          }
        }
        cVar22 = *(char *)(piVar21[4] + 4);
        cVar16 = *(char *)(piVar21[5] + 4);
        if (cVar16 == '\0') {
          pcVar6 = DAT_0800f5f8;
          if (cVar22 != '\0') {
            pcVar6 = DAT_0800f5f4;
          }
        }
        else {
          pcVar6 = pcRam0800f5c4;
          if (cVar22 != '\0') {
            pcVar6 = pcRam0800f5c8;
          }
        }
        if ((*(char *)((int)piVar21 + 0x2b) != '\0') && (*pcRam0800f5cc != '\0')) {
          FUN_080015c4(uRam0800f5d0,0x16,iVar3,0);
        }
        pcVar9 = DAT_0800f5fc;
        if (*pcVar6 == '\0') {
          if (((*DAT_0800f5fc != '\0') && (iVar3 = FUN_080010c4(), iVar3 != 0)) &&
             (*(byte *)(DAT_0800f5ec + 0xc) == uStack00000010)) {
LAB_0800f3fe:
            FUN_080015c4(pcVar9,0x2d,iVar14,0);
          }
        }
        else {
          if ((*pcRam0800f5d4 != '\x01') || (unaff_r7 != uStack00000010)) {
            FUN_080015c4(pcVar6,0x1e,iVar14,0);
          }
          iVar3 = FUN_08009468(&stack0x00000058,piVar21,cVar22,cVar16);
          if (iVar3 != 0) {
            pcVar9 = (char *)&stack0x00000058;
            goto LAB_0800f3fe;
          }
        }
        uVar20 = (uint)*(ushort *)(piVar21 + 7);
        uVar2 = FUN_08000134(uVar20,100);
        if (uRam0800f5d8 < uVar20) {
          FUN_080089c8(&stack0x00000058,DAT_0800f600,uVar2);
        }
        else {
          FUN_08000240(uVar20,100);
          FUN_080089c8(&stack0x00000058,uRam0800f5dc,uVar2,extraout_r1_04);
        }
        FUN_080015c4(&stack0x00000058,0x50,iVar14,0);
        uVar20 = (uint)*(byte *)(piVar21 + 0xb);
        if (9 < uVar20) {
          uVar20 = 0;
        }
        FUN_080015c4(*(undefined4 *)(uVar20 * 4 + DAT_0800f5e0),0x45,iVar14,0);
        if (uVar12 == 0) {
          uVar20 = (uint)*(byte *)(piVar21 + 10);
          if (3 < uVar20) {
            uVar20 = 1;
          }
          in_stack_00000058 = 0;
          if ((char)piVar21[0xd] == '\0') {
            FUN_0801ac7e(&stack0x00000058,*(undefined4 *)(uVar20 * 4 + DAT_0800f5e4));
          }
          else {
            FUN_080089c8(&stack0x00000058,DAT_0800f5e8);
          }
          uVar20 = FUN_080000d4(&stack0x00000058);
          uVar10 = 0x6a;
          if (1 < uVar20) {
            uVar10 = 0x6aU - (int)(uVar20 * 5 + -1) / 2 & 0xff;
          }
          FUN_080015c4(&stack0x00000058,uVar10,iVar14,0);
        }
        if (*pcStack00000024 != '\0') {
          FUN_080015c4(pcStack00000024,0x71,iVar14,0);
        }
      }
      else {
        if (cVar22 == '\x01') {
          iVar3 = piVar21[5];
        }
        else {
          iVar3 = piVar21[4];
        }
        cVar22 = *(char *)(iVar3 + 4);
        if (cVar22 == '\x02') {
          uVar2 = *(undefined2 *)((uint)*(byte *)(iVar3 + 5) * 2 + DAT_0800f310);
          uVar11 = DAT_0800f314;
LAB_0800f29e:
          FUN_080089c8(&stack0x00000040,uVar11,uVar2);
LAB_0800ee2e:
          iVar3 = 0;
        }
        else {
          if (cVar22 == '\x03') {
            uVar2 = *(undefined2 *)((uint)*(byte *)(iVar3 + 5) * 2 + DAT_0800f310);
            uVar11 = DAT_0800f318;
            goto LAB_0800f29e;
          }
          if (cVar22 == '\x01') {
            uVar2 = *(undefined2 *)((uint)*(byte *)(iVar3 + 5) * 2 + DAT_0800f05c);
            FUN_08000240(uVar2,10);
            uVar2 = FUN_08000134(uVar2,10);
            FUN_080089c8(&stack0x00000040,DAT_0800f060,uVar2,extraout_r1_01);
            goto LAB_0800ee2e;
          }
          iVar3 = piVar21[7];
          FUN_08000240((short)iVar3,100);
          uVar2 = FUN_08000134((short)iVar3,100);
          FUN_080089c8(&stack0x00000040,DAT_0800f31c,uVar2,extraout_r1_03);
          iVar3 = -10;
        }
        uVar20 = uStack00000014 + 1 & 0xff;
        FUN_08006998(DAT_0800f064,0x9c,0,uVar20);
        FUN_08003108(pcStack00000024,0xe4,0,uVar20);
        iVar14 = FUN_08001ac0();
        if (iVar14 != 0) {
          if (iVar3 == 0) {
            FUN_08003108(&stack0x00000040,2,0,6);
          }
          uVar20 = (uint)*(ushort *)(piVar21 + 7);
          uVar2 = FUN_08000134(uVar20,100);
          if (DAT_0800f068 < uVar20) {
            FUN_080089c8(&stack0x00000040,DAT_0800f320,uVar2);
          }
          else {
            FUN_08000240(uVar20,100);
            FUN_080089c8(&stack0x00000040,DAT_0800f06c,uVar2,extraout_r1_02);
          }
          FUN_08003108(&stack0x00000040,0x2e,0,6);
        }
      }
      if (*DAT_0800f058 != '\0') {
        if (uVar12 == 0) {
          uVar20 = (uint)*(byte *)(piVar21 + 10);
          if (3 < uVar20) {
            uVar20 = 1;
          }
          in_stack_00000058 = 0;
          if ((char)piVar21[0xd] == '\0') {
            FUN_0801ac7e(&stack0x00000058,*(undefined4 *)(uVar20 * 4 + DAT_0800f070));
LAB_0800eede:
            uVar11 = 0xd0;
          }
          else {
            FUN_080089c8(&stack0x00000058,DAT_0800f074);
            uVar11 = 0xcb;
            if ((char)piVar21[0xd] == '\0') goto LAB_0800eede;
          }
          FUN_08003108(&stack0x00000058,uVar11,0,uStack00000014 + 1 & 0xff);
        }
        uVar20 = uStack00000014 + 1 & 0xff;
        if (*piVar21 != piVar21[2]) {
          in_stack_00000058 = *DAT_0800f078;
          _uStack0000005c = DAT_0800f078[1];
          in_stack_00000060 = DAT_0800f078[2];
          FUN_08000240((char)piVar21[8],3,&stack0x00000064);
          FUN_08006998((&stack0x00000058)[extraout_r1],0xbc,0,uVar20);
        }
        uVar12 = (uint)*(byte *)(piVar21 + 0xb);
        if (9 < uVar12) {
          uVar12 = 0;
        }
        FUN_08003108(*(undefined4 *)(uVar12 * 4 + DAT_0800f07c),0xbc,0,uVar20);
        if ((*DAT_0800f058 != '\0') && (uVar13 == uStack00000010)) {
          if (*DAT_0800f080 == '\0') {
            FUN_080089c8(&stack0x00000040,DAT_0800f5f0,*(undefined1 *)(DAT_0800f5ec + 0x17));
          }
          else {
            FUN_0801ac7e(&stack0x00000040,DAT_0800f084);
          }
          FUN_08003108(&stack0x00000040,0x9b,0,uVar20);
        }
      }
    }
    else if (unaff_r7 == uStack00000010) {
LAB_0800e958:
      if (((*DAT_0800eb94 == '\0') || (*(char *)(DAT_0800eb58 + unaff_r7 * 0x48 + 0xb2) != '\x04'))
         || (6 < (uint)*(ushort *)(unaff_r7 * 2 + DAT_0800eb58) + DAT_0800eb98)) {
        iVar17 = *DAT_0800eb9c;
        if ((iVar17 != 0) && (*(char *)(DAT_0800eb58 + unaff_r7 * 0x48 + 0xb2) != '\x04')) {
          if ((uint)*(ushort *)(unaff_r7 * 2 + DAT_0800eb58) + DAT_0800eb98 < 7) {
            uVar20 = (-(uint)(iVar3 != 0) & 3) + uStack00000014 & 0xff;
            FUN_0800150c(DAT_0800eba4,5,0,uVar20);
            FUN_08000240(iVar17,DAT_0800ebac);
            uVar4 = FUN_08000134(iVar17,DAT_0800ebac);
            uVar11 = DAT_0800eba8;
            FUN_080089c8(&stack0x00000040,DAT_0800eba8,uVar4,extraout_r1_05);
            FUN_08003108(&stack0x00000040,0x38,0,uVar20);
            uVar4 = *DAT_0800ebb0;
            FUN_08000240(uVar4,DAT_0800ebac);
            uVar5 = FUN_08000134(uVar4,DAT_0800ebac);
            uVar4 = extraout_r1_06;
            goto LAB_0800e9d6;
          }
          *DAT_0800eb9c = 0;
        }
      }
      else {
        uVar20 = (-(uint)(iVar3 != 0) & 3) + uStack00000014 & 0xff;
        FUN_0800150c(DAT_0800eba4,5,0,uVar20);
        uVar11 = DAT_0800eba8;
        FUN_080089c8(&stack0x00000040,DAT_0800eba8,0x40,0);
        FUN_08003108(&stack0x00000040,0x38,0,uVar20);
        uVar4 = 0;
        uVar5 = 0x6c;
LAB_0800e9d6:
        FUN_080089c8(&stack0x00000040,uVar11,uVar5,uVar4);
        FUN_08003108(&stack0x00000040,0x38,0,uVar20 + 1 & 0xff);
        iVar3 = FUN_08001ac0();
        if (iVar3 == 0) goto LAB_0800e866;
      }
      if (uVar13 == uStack00000010) {
LAB_0800e994:
        uVar11 = DAT_0800eba0;
        goto LAB_0800ea8e;
      }
      goto LAB_0800ea94;
    }
LAB_0800e866:
    pcVar9 = DAT_0800eb64;
    pcVar6 = DAT_0800eb60;
    iVar3 = DAT_0800eb58;
    piVar21 = piVar21 + 0x12;
    unaff_r4 = unaff_r4 + 1;
    pbStack00000028 = pbStack00000028 + 1;
    if (uStack00000010 != 0) {
      if (*DAT_0800eb60 != '\0') {
        FUN_0800f550();
      }
      FUN_080010c4();
      if (*DAT_0800eb68 == '\0') {
        FUN_0800f542();
      }
      cVar22 = '\x01';
      if (*pcVar9 != '\x01') {
        FUN_0800f542();
        cVar22 = extraout_r3;
      }
      *pcVar6 = cVar22 + '\x01';
      if (((*DAT_0800eb6c == '\0') || (*DAT_0800eb70 != '\0')) && (*DAT_0800eb74 == '\0')) {
        *DAT_0800eb78 = '\0';
        *DAT_0800eb7c = 0;
        FUN_0800078c(5);
        FUN_0800d234();
      }
      iVar14 = FUN_08001ac0();
      uVar11 = 1;
      if ((iVar14 == 0) && (unaff_r7 != 0)) {
        uVar11 = 0x21;
      }
      FUN_080015c4(DAT_0800eb80,0xc,uVar11,0);
      iVar14 = FUN_08001ac0();
      if (iVar14 == 0) {
        if (unaff_r7 != 0) {
          FUN_0800f588();
        }
        FUN_080016ac(2,0x18,0x7d,0x1e);
        FUN_080018a4(0x33,2,0x1a);
        FUN_08001a30(DAT_0800eb84,2);
      }
      if (*DAT_0800eb88 != '\0') {
        FUN_08009290();
      }
      if (*DAT_0800eb8c != '\0') {
        FUN_08009098();
      }
      if (*DAT_0800eb90 != '\0') {
        FUN_08008f98();
      }
      if ((*(char *)(iVar3 + 0x19) != '\0') && (*DAT_0800e808 != '\0')) {
        FUN_08001648(DAT_0800e80c);
      }
      FUN_08003cb4();
      return;
    }
    uStack00000010 = 1;
  } while( true );
}


