
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0800e82c(uint param_1)

{
  ushort uVar1;
  byte bVar2;
  undefined2 uVar3;
  int iVar4;
  int iVar5;
  undefined4 uVar6;
  byte *pbVar7;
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
  uint uVar8;
  undefined1 uVar9;
  undefined4 uVar10;
  uint uVar11;
  char extraout_r3;
  uint uVar12;
  int iVar13;
  undefined1 *puVar14;
  char cVar15;
  ushort *unaff_r4;
  char *pcVar16;
  undefined4 *puVar17;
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
  
  piVar21 = (int *)0x20000e50;
  pbStack00000028 = &DAT_20000f01;
  uStack00000010 = param_1;
  do {
    iVar4 = FUN_08001ac0();
    iVar5 = _DAT_2000112c;
    uStack00000014 = 0;
    if (iVar4 == 0) {
      uStack00000014 = uStack00000010 << 2;
    }
    uVar12 = (uint)DAT_20000ddd;
    iVar13 = uStack00000014 * 0x80;
    if (iVar4 == 0) {
      if (unaff_r7 != uStack00000010) goto LAB_0800e958;
      uVar10 = 0x801daf6;
      if (uVar12 == unaff_r7) goto LAB_0800e994;
LAB_0800ea8e:
      FUN_0801acb8(iVar13 + 0x200011be,uVar10,6);
LAB_0800ea94:
      uStack00000018 = *(uint *)piVar21[4];
      uVar9 = (undefined1)uStack00000014;
      if (DAT_200010dc == '\x01') {
        cVar22 = unaff_r7 == uStack00000010;
      }
      else {
        iVar5 = FUN_080010c4();
        if (iVar5 == 0) {
          iVar5 = FUN_08001ac0();
          if ((iVar5 == 0) && (DAT_20001035 == uStack00000010)) {
            uVar10 = 0x21;
            if (uStack00000010 == 0) {
              uVar10 = 1;
            }
            FUN_080015c4(0x801daaa,10,uVar10,0);
          }
          if (DAT_20000db9 == '\x01') {
            DAT_20000db9 = '\x02';
          }
          uVar9 = 0xff;
          puVar18 = &DAT_200000a0;
LAB_0800eb3c:
          *puVar18 = uVar9;
        }
        else {
          puVar18 = &DAT_20000db9;
          if ((DAT_20000ddc == uStack00000010) && (*pbStack00000028 == 0)) {
            DAT_20000db9 = '\x01';
            puVar18 = &DAT_200000a0;
            DAT_20000db8 = '\0';
            goto LAB_0800eb3c;
          }
          if (DAT_20000db9 == '\x01') {
            uVar9 = 2;
            goto LAB_0800eb3c;
          }
        }
        cVar22 = '\x02';
      }
      uVar11 = (uint)*unaff_r4;
      if (uVar11 < 999) {
        if ((DAT_20000dcb == '\0') || (DAT_20000ddd != uStack00000010)) {
          uVar10 = 0x801daad;
          iVar5 = uVar11 + 1;
        }
        else {
          iVar5 = FUN_08001a98();
          uVar10 = 0x801dab1;
        }
        FUN_080089c8(&stack0x00000040,uVar10,iVar5);
        FUN_08006998(&stack0x00000040,1,0,uStack00000014 + 1 & 0xff);
      }
      else if (uVar11 - 999 < 7) {
        pcVar16 = (char *)FUN_08004f7c(uStack00000018);
        if ((pcVar16 == (char *)0x0) || (*pcVar16 == '\0')) {
          pcVar16 = (char *)0x801da3f;
        }
        FUN_0801acca(&stack0x00000058,pcVar16,6);
        uVar10 = 0x29;
        _uStack0000005c = (uint3)uStack0000005c;
        if (uStack00000014 == 0) {
          uVar10 = 9;
        }
        FUN_0800174c(&stack0x00000058,4,uVar10,0);
      }
      bVar2 = *pbStack00000028;
      uVar11 = (uint)bVar2;
      if (uVar11 == 0) {
        if (((DAT_20000dcb != '\0') && (*unaff_r4 - 999 < 7)) && (DAT_20000ddd == uStack00000010)) {
          uVar10 = FUN_08001a98();
          FUN_080089c8(&stack0x00000040,0x801da66,(99999999 < uStack00000018) + '\x03',uVar10);
          uStack00000014 = uStack00000014 & 0xff;
          if (uStack00000018 < 100000000) {
            FUN_08006998((int)&stack0x00000044 + 3,0x71,0,uStack00000014 + 1);
            in_stack_00000044._3_1_ = bVar2;
            FUN_08002e7c(&stack0x00000040,0x20,uStack00000014);
          }
          else {
            FUN_0800150c(&stack0x00000040,0x20,0,uStack00000014);
          }
          goto LAB_0800e866;
        }
        if ((DAT_200010dc == '\x01') && (unaff_r7 == uStack00000010)) {
          uStack00000018 = *(uint *)piVar21[5];
        }
        if (*unaff_r4 < 999) {
          pbVar7 = (byte *)FUN_080047d4();
          if (*pbVar7 < 0x80) {
            puVar18 = (undefined1 *)(uint)pbVar7[1];
            if ((undefined1 *)0x14 < puVar18) {
              puVar18 = (undefined1 *)0x0;
            }
            FUN_0801a9f4(&stack0x00000058,0,5);
            if (puVar18 == (undefined1 *)0x0) {
              if (-1 < (int)((uint)*pbVar7 << 0x1a)) {
                FUN_0801ac7e(&stack0x00000058,0x801de05);
                goto LAB_0800ef80;
              }
              FUN_0801ac7e(&stack0x00000058,0x801d774);
              cVar15 = 'y';
            }
            else {
              if (DAT_20000df0 == 2) {
                uVar10 = 0x801d61e;
                puVar14 = puVar18;
              }
              else {
                iVar5 = FUN_080083d4(puVar18,&stack0x0000003c);
                uVar10 = 0x801d84d;
                puVar14 = &stack0x0000003c;
                if (iVar5 != 0) {
                  FUN_0800837c(&stack0x00000058,5,0x801d84d,puVar14);
                  cVar15 = 'q';
                  goto LAB_0800ed5e;
                }
              }
              FUN_0800837c(&stack0x00000058,5,uVar10,puVar14);
LAB_0800ef80:
              cVar15 = 'u';
            }
LAB_0800ed5e:
            if ((((int)((uint)*pbVar7 << 0x1a) < 0) && (puVar18 != (undefined1 *)0x0)) &&
               (iVar5 = FUN_080000d4(&stack0x00000058), iVar5 != 4)) {
              FUN_0801ac48(&stack0x00000058,0x801d774);
              cVar15 = cVar15 + -4;
            }
            uVar10 = 0x29;
            if (uStack00000014 == 0) {
              uVar10 = 9;
            }
            puVar17 = &stack0x00000058;
          }
          else {
            uVar10 = 0x29;
            if (uStack00000014 == 0) {
              uVar10 = 9;
            }
            cVar15 = 'z';
            puVar17 = (undefined4 *)0x801df18;
          }
          FUN_0800174c(puVar17,cVar15,uVar10,0);
          uVar20 = (uint)DAT_20000df0;
          if (uVar20 == 1) {
            FUN_080089c8(&stack0x00000040,0x801dab7,*unaff_r4 + 1);
            uVar8 = uStack00000014 & 0xff;
LAB_0800f040:
            cVar15 = ' ';
            uVar20 = uVar8;
            goto LAB_0800f0fa;
          }
          if (uVar20 < 2) {
            FUN_08000240(uStack00000018,100000);
            uVar10 = FUN_08000134(uStack00000018,100000);
            FUN_080089c8(&stack0x00000040,0x801da70,uVar10,extraout_r1_07);
            if (99999999 < uStack00000018) goto LAB_0800f23a;
            if (((DAT_20001110 == '\0') || (DAT_2000110f != '\0')) || (unaff_r7 != uStack00000010))
            {
              FUN_08006998((int)&stack0x00000044 + 3,0x70,0,(uStack00000014 & 0xff) + 1);
            }
            goto LAB_0800f01e;
          }
          if (uVar20 - 2 < 2) {
            FUN_08004f30(&stack0x00000040,*unaff_r4);
            if (in_stack_00000040 == '\0') {
              FUN_080089c8(&stack0x00000040,0x801dab7,*unaff_r4 + 1);
            }
            uVar20 = uStack00000014 & 0xff;
            if (DAT_20000df0 == 2) {
              bVar2 = FUN_080000d4(&stack0x00000040);
              cVar15 = '\0';
              if ((byte)(bVar2 * '\b') < 0x70) {
                cVar15 = (bVar2 & 0x1f) * -8 + 'p';
              }
              goto LAB_0800f0fa;
            }
            iVar5 = FUN_08001ac0();
            if (iVar5 == 0) {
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
            FUN_080089c8(&stack0x00000040,0x801daad,*unaff_r4 + 1);
            iVar5 = uVar20 + 1;
            if (unaff_r7 == uStack00000010) {
              FUN_08003108(&stack0x00000040,1,0,iVar5);
            }
            else {
              FUN_08006998(&stack0x00000040,1,0,iVar5);
            }
            FUN_08000240(uStack00000018,100000);
            uVar10 = FUN_08000134(uStack00000018,100000);
            FUN_080089c8(&stack0x00000040,0x801dabf,uVar10,extraout_r1_08);
            iVar4 = FUN_08001ac0();
            if (iVar4 != 0) {
              uVar8 = uVar20 + 3;
              if (99999999 < uStack00000018) goto LAB_0800f040;
              if (((DAT_20001110 == '\0') || (DAT_2000110f != '\0')) || (unaff_r7 != uStack00000010)
                 ) {
                FUN_08006998((int)&stack0x00000044 + 3,0x71,0,uVar20 + 4 & 0xff);
              }
              uVar10 = 0x20;
              goto LAB_0800f19e;
            }
            FUN_08003108(&stack0x00000040,0x24,0,iVar5);
          }
        }
        else {
          FUN_08000240(uStack00000018,100000);
          uVar10 = FUN_08000134(uStack00000018,100000);
          FUN_080089c8(&stack0x00000040,0x801da70,uVar10,extraout_r1_09);
          if (99999999 < uStack00000018) {
LAB_0800f23a:
            cVar15 = '\x1e';
            uVar20 = uStack00000014 & 0xff;
LAB_0800f0fa:
            puVar18 = &stack0x00000040;
            goto LAB_0800eb0e;
          }
          if (((DAT_20001110 == '\0') || (DAT_2000110f != '\0')) || (unaff_r7 != uStack00000010)) {
            FUN_08003108((int)&stack0x00000044 + 3,0x70,0,(uStack00000014 & 0xff) + 1);
          }
LAB_0800f01e:
          uVar8 = uStack00000014 & 0xff;
          uVar10 = 0x1e;
LAB_0800f19e:
          in_stack_00000044._3_1_ = 0;
          FUN_08002e7c(&stack0x00000040,uVar10,uVar8);
        }
      }
      else {
        if (6 < uVar11) goto LAB_0800edac;
        uVar20 = uStack00000014 & 0xff;
        cVar15 = '\x1f';
        puVar18 = *(undefined1 **)(uVar11 * 4 + 0x801e904);
LAB_0800eb0e:
        FUN_0800150c(puVar18,cVar15,0,uVar20);
      }
LAB_0800edac:
      if (cVar22 == '\x01') {
        iVar5 = 0;
        if (*(char *)(_DAT_20000f10 + 0x34) == '\0') {
          iVar5 = 4;
          if ((*(char *)(_DAT_20000f10 + 0x28) != '\x02') &&
             (iVar5 = 6, *(char *)(_DAT_20000f10 + 0x28) != '\x03')) {
            iVar5 = 2;
          }
        }
        iVar4 = iVar13 + 0x200012ce;
        do {
          iVar19 = iVar4 + 3;
          FUN_0801a9f4(iVar4,0x3e,2);
          iVar4 = iVar19;
        } while (iVar13 + 0x200012d1 + iVar5 * 3 != iVar19);
      }
      in_stack_00000040 = '\0';
      pcStack00000024 = (char *)0x801ea29;
      if (*(byte *)((int)piVar21 + 0x32) != 0) {
        pcStack00000024 = (char *)((uint)*(byte *)((int)piVar21 + 0x32) * 4 + 0x801ea29);
      }
      if (uStack00000014 == 0) {
        iVar5 = 1;
      }
      else {
        iVar5 = 0x21;
      }
      iVar4 = iVar5 + 0x10;
      if (DAT_20000f27 == '\0') {
        if (unaff_r7 == uStack00000010) {
          if (DAT_20000f2f == '\0') {
            FUN_080089c8(&stack0x00000040,0x801dada,DAT_20000de7);
          }
          else {
            FUN_0801ac7e(&stack0x00000040,0x801dad6);
          }
          FUN_080015c4(&stack0x00000040,4,iVar4,0);
        }
        if (*piVar21 != piVar21[2]) {
          in_stack_00000058 = _DAT_0801d598;
          _uStack0000005c = _DAT_0801d59c;
          in_stack_00000060 = _DAT_0801d5a0;
          FUN_08000240((char)piVar21[8],3,&stack0x00000064);
          if (extraout_r1_00 != 0) {
            FUN_080015c4((&stack0x00000058)[extraout_r1_00],0x15,iVar5,0);
          }
        }
        cVar22 = *(char *)(piVar21[4] + 4);
        cVar15 = *(char *)(piVar21[5] + 4);
        if (cVar15 == '\0') {
          pcVar16 = &DAT_0801da4e;
          if (cVar22 == '\0') {
            pcVar16 = (char *)0x801dafc;
          }
        }
        else {
          pcVar16 = (char *)0x801da4a;
          if (cVar22 != '\0') {
            pcVar16 = (char *)0x801da46;
          }
        }
        if ((*(char *)((int)piVar21 + 0x2b) != '\0') && (DAT_20000f1f != '\0')) {
          FUN_080015c4(0x801da9d,0x16,iVar5,0);
        }
        if (*pcVar16 == '\0') {
          puVar17 = (undefined4 *)&DAT_20000da8;
          if (((DAT_20000da8 != '\0') && (iVar5 = FUN_080010c4(), iVar5 != 0)) &&
             (DAT_20000ddc == uStack00000010)) {
LAB_0800f3fe:
            FUN_080015c4(puVar17,0x2d,iVar4,0);
          }
        }
        else {
          if ((DAT_200010dc != '\x01') || (unaff_r7 != uStack00000010)) {
            FUN_080015c4(pcVar16,0x1e,iVar4,0);
          }
          iVar5 = FUN_08009468(&stack0x00000058,piVar21,cVar22,cVar15);
          if (iVar5 != 0) {
            puVar17 = &stack0x00000058;
            goto LAB_0800f3fe;
          }
        }
        uVar1 = *(ushort *)(piVar21 + 7);
        uVar3 = FUN_08000134(uVar1,100);
        if (uVar1 < 10000) {
          FUN_08000240(uVar1,100);
          FUN_080089c8(&stack0x00000058,0x801dadf,uVar3,extraout_r1_04);
        }
        else {
          FUN_080089c8(&stack0x00000058,0x801d935,uVar3);
        }
        FUN_080015c4(&stack0x00000058,0x50,iVar4,0);
        uVar20 = (uint)*(byte *)(piVar21 + 0xb);
        if (9 < uVar20) {
          uVar20 = 0;
        }
        FUN_080015c4(*(undefined4 *)(uVar20 * 4 + 0x801e8dc),0x45,iVar4,0);
        if (uVar11 == 0) {
          uVar20 = (uint)*(byte *)(piVar21 + 10);
          if (3 < uVar20) {
            uVar20 = 1;
          }
          in_stack_00000058 = 0;
          if ((char)piVar21[0xd] == '\0') {
            FUN_0801ac7e(&stack0x00000058,*(undefined4 *)(uVar20 * 4 + 0x801e8c8));
          }
          else {
            FUN_080089c8(&stack0x00000058,0x801dae7);
          }
          uVar20 = FUN_080000d4(&stack0x00000058);
          uVar8 = 0x6a;
          if (1 < uVar20) {
            uVar8 = 0x6aU - (int)(uVar20 * 5 + -1) / 2 & 0xff;
          }
          FUN_080015c4(&stack0x00000058,uVar8,iVar4,0);
        }
        if (*pcStack00000024 != '\0') {
          FUN_080015c4(pcStack00000024,0x71,iVar4,0);
        }
      }
      else {
        if (cVar22 == '\x01') {
          iVar5 = piVar21[5];
        }
        else {
          iVar5 = piVar21[4];
        }
        cVar22 = *(char *)(iVar5 + 4);
        if (cVar22 == '\x02') {
          uVar3 = *(undefined2 *)((uint)*(byte *)(iVar5 + 5) * 2 + 0x801f63c);
          uVar10 = 0x801d90c;
LAB_0800f29e:
          FUN_080089c8(&stack0x00000040,uVar10,uVar3);
LAB_0800ee2e:
          iVar5 = 0;
        }
        else {
          if (cVar22 == '\x03') {
            uVar3 = *(undefined2 *)((uint)*(byte *)(iVar5 + 5) * 2 + 0x801f63c);
            uVar10 = 0x801d777;
            goto LAB_0800f29e;
          }
          if (cVar22 == '\x01') {
            uVar3 = *(undefined2 *)((uint)*(byte *)(iVar5 + 5) * 2 + 0x801f5d8);
            FUN_08000240(uVar3,10);
            uVar3 = FUN_08000134(uVar3,10);
            FUN_080089c8(&stack0x00000040,0x801d678,uVar3,extraout_r1_01);
            goto LAB_0800ee2e;
          }
          iVar5 = piVar21[7];
          FUN_08000240((short)iVar5,100);
          uVar3 = FUN_08000134((short)iVar5,100);
          FUN_080089c8(&stack0x00000040,0x801dac9,uVar3,extraout_r1_03);
          iVar5 = -10;
        }
        uVar20 = uStack00000014 + 1 & 0xff;
        FUN_08006998(0x801dafc,0x9c,0,uVar20);
        FUN_08003108(pcStack00000024,0xe4,0,uVar20);
        iVar4 = FUN_08001ac0();
        if (iVar4 != 0) {
          if (iVar5 == 0) {
            FUN_08003108(&stack0x00000040,2,0,6);
          }
          uVar1 = *(ushort *)(piVar21 + 7);
          uVar3 = FUN_08000134(uVar1,100);
          if (uVar1 < 10000) {
            FUN_08000240(uVar1,100);
            FUN_080089c8(&stack0x00000040,0x801dac9,uVar3,extraout_r1_02);
          }
          else {
            FUN_080089c8(&stack0x00000040,0x801dad2,uVar3);
          }
          FUN_08003108(&stack0x00000040,0x2e,0,6);
        }
      }
      if (DAT_20000f27 != '\0') {
        if (uVar11 == 0) {
          uVar11 = (uint)*(byte *)(piVar21 + 10);
          if (3 < uVar11) {
            uVar11 = 1;
          }
          in_stack_00000058 = 0;
          if ((char)piVar21[0xd] == '\0') {
            FUN_0801ac7e(&stack0x00000058,*(undefined4 *)(uVar11 * 4 + 0x801e8c8));
LAB_0800eede:
            uVar10 = 0xd0;
          }
          else {
            FUN_080089c8(&stack0x00000058,0x801dae7);
            uVar10 = 0xcb;
            if ((char)piVar21[0xd] == '\0') goto LAB_0800eede;
          }
          FUN_08003108(&stack0x00000058,uVar10,0,uStack00000014 + 1 & 0xff);
        }
        uVar11 = uStack00000014 + 1 & 0xff;
        if (*piVar21 != piVar21[2]) {
          in_stack_00000058 = _DAT_0801d598;
          _uStack0000005c = _DAT_0801d59c;
          in_stack_00000060 = _DAT_0801d5a0;
          FUN_08000240((char)piVar21[8],3,&stack0x00000064);
          FUN_08006998((&stack0x00000058)[extraout_r1],0xbc,0,uVar11);
        }
        uVar20 = (uint)*(byte *)(piVar21 + 0xb);
        if (9 < uVar20) {
          uVar20 = 0;
        }
        FUN_08003108(*(undefined4 *)(uVar20 * 4 + 0x801e8dc),0xbc,0,uVar11);
        if ((DAT_20000f27 != '\0') && (uVar12 == uStack00000010)) {
          if (DAT_20000f2f == '\0') {
            FUN_080089c8(&stack0x00000040,0x801dada,DAT_20000de7);
          }
          else {
            FUN_0801ac7e(&stack0x00000040,0x801dad6);
          }
          FUN_08003108(&stack0x00000040,0x9b,0,uVar11);
        }
      }
    }
    else if (unaff_r7 == uStack00000010) {
LAB_0800e958:
      if (((DAT_20001130 == '\0') || ((&DAT_20000e82)[unaff_r7 * 0x48] != '\x04')) ||
         (6 < *(ushort *)(&DAT_20000dd0 + unaff_r7 * 2) - 999)) {
        if ((_DAT_2000112c != 0) && ((&DAT_20000e82)[unaff_r7 * 0x48] != '\x04')) {
          if (*(ushort *)(&DAT_20000dd0 + unaff_r7 * 2) - 999 < 7) {
            uVar11 = (-(uint)(iVar4 != 0) & 3) + uStack00000014 & 0xff;
            FUN_0800150c(0x801dca2,5,0,uVar11);
            FUN_08000240(iVar5,100000);
            uVar10 = FUN_08000134(iVar5,100000);
            FUN_080089c8(&stack0x00000040,0x801da70,uVar10,extraout_r1_05);
            FUN_08003108(&stack0x00000040,0x38,0,uVar11);
            uVar10 = _DAT_20001128;
            FUN_08000240(_DAT_20001128,100000);
            uVar6 = FUN_08000134(uVar10,100000);
            uVar10 = extraout_r1_06;
            goto LAB_0800e9d6;
          }
          _DAT_2000112c = 0;
        }
      }
      else {
        uVar11 = (-(uint)(iVar4 != 0) & 3) + uStack00000014 & 0xff;
        FUN_0800150c(0x801dca2,5,0,uVar11);
        FUN_080089c8(&stack0x00000040,0x801da70,0x40,0);
        FUN_08003108(&stack0x00000040,0x38,0,uVar11);
        uVar10 = 0;
        uVar6 = 0x6c;
LAB_0800e9d6:
        FUN_080089c8(&stack0x00000040,0x801da70,uVar6,uVar10);
        FUN_08003108(&stack0x00000040,0x38,0,uVar11 + 1 & 0xff);
        iVar5 = FUN_08001ac0();
        if (iVar5 == 0) goto LAB_0800e866;
      }
      if (uVar12 == uStack00000010) {
LAB_0800e994:
        uVar10 = 0x801daef;
        goto LAB_0800ea8e;
      }
      goto LAB_0800ea94;
    }
LAB_0800e866:
    piVar21 = piVar21 + 0x12;
    unaff_r4 = unaff_r4 + 1;
    pbStack00000028 = pbStack00000028 + 1;
    if (uStack00000010 != 0) {
      if (DAT_20000d58 != '\0') {
        FUN_0800f550();
      }
      FUN_080010c4();
      if (DAT_20000f2d == '\0') {
        FUN_0800f542();
      }
      cVar22 = '\x01';
      if (DAT_200010dc != '\x01') {
        FUN_0800f542();
        cVar22 = extraout_r3;
      }
      DAT_20000d58 = cVar22 + '\x01';
      if (((DAT_200010ba == '\0') || (DAT_200010d5 != '\0')) && (DAT_20000d3a == '\0')) {
        DAT_20000db9 = DAT_20000d3a;
        DAT_20000db8 = DAT_20000d3a;
        FUN_0800078c(5);
        FUN_0800d234();
      }
      iVar5 = FUN_08001ac0();
      uVar10 = 1;
      if ((iVar5 == 0) && (unaff_r7 != 0)) {
        uVar10 = 0x21;
      }
      FUN_080015c4(0x801daa7,0xc,uVar10,0);
      iVar5 = FUN_08001ac0();
      if (iVar5 == 0) {
        if (unaff_r7 != 0) {
          FUN_0800f588();
        }
        FUN_080016ac(2,0x18,0x7d,0x1e);
        FUN_080018a4(0x33,2,0x1a);
        FUN_08001a30(0x801e8bd,2);
      }
      if (DAT_20001038 != '\0') {
        FUN_08009290();
      }
      if (DAT_2000103b != '\0') {
        FUN_08009098();
      }
      if (DAT_2000103c != '\0') {
        FUN_08008f98();
      }
      if ((DAT_20000de9 != '\0') && (DAT_20000faa != '\0')) {
        FUN_08001648(0x801d66f);
      }
      FUN_08003cb4();
      return;
    }
    uStack00000010 = 1;
  } while( true );
}

