
/* WARNING: Function: __gnu_thumb1_case_sqi replaced with injection: switchS8_r0 */
/* WARNING (jumptable): Removing unreachable block (ram,0x0801a126) */
/* WARNING: Removing unreachable block (ram,0x0801a126) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* WARNING: Restarted to delay deadcode elimination for space: ram */

void FUN_08018e5a(void)

{
  char cVar1;
  short sVar2;
  int iVar3;
  uint uVar4;
  short extraout_r1;
  undefined1 uVar5;
  undefined2 *puVar6;
  undefined2 *extraout_r2;
  short sVar7;
  undefined1 *puVar8;
  undefined1 *extraout_r3;
  undefined1 *extraout_r3_00;
  undefined4 uVar9;
  undefined4 extraout_r3_01;
  char cVar10;
  byte bVar11;
  ushort uVar12;
  undefined1 *unaff_r5;
  undefined1 *puVar13;
  uint uVar14;
  undefined1 *unaff_r6;
  undefined2 *unaff_r7;
  bool bVar15;
  bool bVar16;
  undefined2 *in_stack_0000000c;
  undefined2 in_stack_00000028;
  undefined4 in_stack_00000038;
  
  do {
    _DAT_40003000 = 0xaaaa;
    iVar3 = FUN_08001e48(1);
    if (iVar3 != 0) {
      FUN_0800c148(1);
    }
    uVar4 = _DAT_20001060;
    if (DAT_200010dc == '\x01') {
      if ((DAT_20000f8c != '\0') || (DAT_20000f7e != '\0')) {
        unaff_r5 = &DAT_20001060;
        unaff_r6 = (undefined1 *)(uint)DAT_20000f21;
        if ((undefined1 *)0x1 < unaff_r6) {
          if (DAT_20000df6 == 0) {
            if ((_DAT_20001060 == 0) || (_DAT_20001060 == 0xfa)) {
              _DAT_50000814 = _DAT_50000814 ^ 0x2000;
            }
          }
          else {
            if (_DAT_20001060 == 0) {
              iVar3 = 0x121;
            }
            else {
              if (_DAT_20001060 != 15000) goto LAB_08018eba;
              iVar3 = 0x120;
            }
            FUN_0800055c((&DAT_20000dd0)[iVar3]);
          }
        }
LAB_08018eba:
        _DAT_20001060 = uVar4 + 1;
        if (unaff_r6 == (undefined1 *)0x3) {
          if (DAT_20000df6 == 0) {
            uVar4 = 79000;
          }
          else {
            uVar4 = 74000;
          }
          if (uVar4 < _DAT_20001060) goto LAB_08018ed8;
        }
        else if ((76000 < _DAT_20001060) && (_DAT_20001060 = 0, unaff_r6 == (undefined1 *)0x1)) {
LAB_08018ed8:
          _DAT_20001060 = 0;
          FUN_0800415c();
          FUN_0800d198(_DAT_200000b6,0x1e,1);
          _DAT_200000b6 = _DAT_200000b6 + 100;
        }
      }
      if ((DAT_20000f88 != '\0') || (DAT_20000f7e != '\0')) {
        DAT_20000f88 = '\0';
        if ((_DAT_20001558 != 0) || (DAT_20000df6 == 0x3d)) {
          FUN_0800055c(DAT_20000ef1);
        }
        DAT_20000f8c = '\0';
        _DAT_200000b6 = 800;
        FUN_08015048();
        FUN_0800d5bc(8);
        FUN_080013b4(4);
        FUN_08001b58();
      }
    }
    if (DAT_20000f9c == '\0') {
      if (DAT_200010dc != '\x01') {
        FUN_08000c20();
      }
      iVar3 = FUN_08000ed0();
      if (iVar3 == 0) {
        unaff_r6 = &DAT_20001130;
        if (((DAT_20001130 != '\0') && (DAT_200000b8 != '\0')) && (DAT_20000fce == 0)) {
          FUN_08010cc0();
          iVar3 = FUN_08000ed0();
          if (iVar3 != 0) goto LAB_08019092;
        }
        if (((((DAT_20000df3 == '\0') || (DAT_200000b4 == '\0')) ||
             ((DAT_20001130 != '\0' || ((DAT_20000fce != 0 || (DAT_20000fb6 != '\0')))))) ||
            (DAT_200010dc == '\x05')) || ((DAT_20000e82 == '\x04' || (DAT_20000eca == '\x04'))))
        goto LAB_08019092;
        FUN_08010464();
        unaff_r6 = &DAT_20000fcb;
        if ((DAT_20000fcb != '\0') && (DAT_20000d3a == '\0')) {
          FUN_08001b80(0);
        }
        DAT_20000fcb = '\0';
        DAT_20001124 = 0;
        DAT_200000b4 = '\0';
        DAT_20000fca = 0;
      }
      else {
LAB_08019092:
        iVar3 = FUN_08001378();
        if ((iVar3 == 0) || ((DAT_20000fce != 0 || (DAT_20000fa6 != '\0')))) {
          if ((DAT_20000df3 != '\0') &&
             (((DAT_20000fce == 0 && (uVar4 = (uint)DAT_20000ddd, DAT_20000ddc != uVar4)) &&
              ((DAT_20000e82 == '\x04' || (DAT_20000eca == '\x04')))))) {
            *(byte *)(in_stack_0000000c + 6) = DAT_20000ddd;
            _DAT_20000f10 = in_stack_0000000c + uVar4 * 0x24 + 0x40;
            FUN_0800fe1c(0);
            goto LAB_08019112;
          }
        }
        else {
          FUN_0800d7e8();
          if ((((DAT_200000ab != '\x06') && (DAT_20000fcb != '\0')) &&
              (iVar3 = FUN_080010c4(), iVar3 == 0)) && (_DAT_20000f7c == 0)) {
            DAT_20000fcb = '\0';
            DAT_20000fd2 = '\x01';
            DAT_20000f98 = 1;
          }
          if (DAT_20000ddc == DAT_20000ddd) {
            DAT_20000ddc = DAT_20000ddc == 0;
            iVar3 = 0;
            if ((bool)DAT_20000ddc) {
              iVar3 = 0x48;
            }
            _DAT_20000f10 = (undefined2 *)((int)in_stack_0000000c + iVar3 + 0x80);
            FUN_0800fe1c(0);
            DAT_20000fcb = '\0';
LAB_08019112:
            DAT_20000f98 = 1;
            DAT_20000fd2 = '\x01';
          }
        }
      }
      if (DAT_20000ded != '\0') {
        if (_DAT_20000fb8 == 0) {
          if (_DAT_20000fba != 0) goto LAB_0801920c;
        }
        else {
          _DAT_20000fba = 0;
          DAT_20000fb5 = '\0';
        }
        if ((DAT_200010dc - 2U & 0xfd) != 0) {
          if (DAT_20000fb6 == '\0') {
            if (DAT_20000fb5 != '\0') {
              DAT_20000fb6 = '\x01';
              if (DAT_200010dc == '\x05') {
                FUN_0800f7d0();
              }
              if ((DAT_200010dc != '\x01') && (DAT_20000f7e == '\0')) {
                FUN_0800fc4c();
                DAT_20000fd2 = '\x01';
              }
            }
          }
          else {
            if (DAT_20000fb5 == '\0') {
              if (_DAT_20000fda == 0) {
                DAT_20000fb6 = '\0';
              }
            }
            else {
              _DAT_20000fda = 0x32;
            }
            if (((DAT_200010dc == '\x01') && (DAT_20000fce == 0)) && (DAT_20000fb6 == '\0')) {
              if ((DAT_20000fc6 == '\0') && (FUN_08015048(), DAT_20000e0f != '\0')) {
                DAT_20000f96 = DAT_20000e0f * '\n';
              }
              else {
                FUN_0800f7d0(0);
              }
              DAT_20000f98 = 1;
              DAT_20000fd2 = '\x01';
              DAT_20000fc6 = '\0';
            }
          }
        }
      }
LAB_0801920c:
      unaff_r5 = &DAT_20000f7b;
      if (DAT_20000f7b != '\0') {
        if ((((DAT_20000fce == 0) && (DAT_20000fcc == '\0')) &&
            ((DAT_20000df5 != '\0' &&
             (((DAT_20000f9e == '\0' && (DAT_20000d3a == '\0' && DAT_20001130 == '\0')) &&
              (*(char *)(_DAT_20000f10 + 0x19) != '\x04')))))) &&
           (*(char *)(_DAT_20000f0c + 0x32) != '\x04')) {
          FUN_0800f7d0(5);
        }
        else {
          _DAT_200000b2 = 1000;
        }
        DAT_20000f7b = '\0';
      }
      if ((DAT_20000f7a != '\0') && (DAT_200010dc == '\x05')) {
        unaff_r6 = &DAT_20001555;
        unaff_r5 = &DAT_200010b8;
        if (DAT_20001555 == '\0') {
          if ((((DAT_20000df3 == '\0') || (DAT_20001130 != '\0')) || (DAT_20000f9e != '\0')) ||
             (DAT_20001135 != '\0')) {
            _DAT_200010b8 = (ushort)*(byte *)((int)in_stack_0000000c + 0x25) * 10;
            DAT_20001555 = '\x01';
            DAT_20001135 = '\0';
            FUN_080041a4();
            FUN_0800090c();
            FUN_0800078c(0);
          }
          else {
            if ((*(char *)(_DAT_20000f10 + 0x19) != '\x04') &&
               (*(char *)(_DAT_20000f0c + 0x32) != '\x04')) {
              FUN_08010464();
            }
            _DAT_200010b8 = 10;
            DAT_20001135 = '\x01';
          }
        }
        else {
          FUN_080008d0();
          if (DAT_20000ded != '\0') {
            FUN_08004114(_DAT_20000ee4,_DAT_20000ee6);
          }
          cVar10 = DAT_20000f9e;
          if (((DAT_20000df3 != '\0') && (DAT_20001130 == '\0')) &&
             ((DAT_20000f9e == '\0' &&
              ((*(char *)(_DAT_20000f10 + 0x19) != '\x04' &&
               (*(char *)(_DAT_20000f0c + 0x32) != '\x04')))))) {
            FUN_08010464();
            DAT_20001135 = cVar10;
          }
          FUN_080010dc();
          _DAT_200010b8 = 10;
          DAT_20001555 = '\0';
        }
        DAT_20000f7a = '\0';
      }
    }
  } while (DAT_20000fd4 == '\0');
  DAT_20000fd4 = 0;
  if ((DAT_20000fe2 != '\0') && (DAT_20000fe2 = '\0', DAT_20000fe3 != '\0')) {
    DAT_20000fe3 = '\0';
    FUN_080046b8(0xa010);
    *unaff_r7 = *in_stack_0000000c;
    unaff_r7[1] = in_stack_0000000c[4];
    unaff_r7[2] = in_stack_0000000c[2];
    unaff_r7[3] = in_stack_0000000c[1];
    unaff_r7[4] = in_stack_0000000c[5];
    unaff_r7[5] = in_stack_0000000c[3];
    FUN_08006c0c(0xa010);
  }
  FUN_0800301c();
  _DAT_20000fc4 = _DAT_20000fc4 + 1;
  if (*(char *)(_DAT_20000f10 + 0x19) == '\x01') {
    FUN_080041c8(DAT_20000ddc);
  }
  iVar3 = FUN_08001e48(0);
  if (iVar3 != 0) {
    FUN_0800c148(0);
  }
  FUN_08002cc4();
  FUN_08003808();
  if (DAT_2000154c != '\0') {
    FUN_08011214();
  }
  if (DAT_20000f9c != '\0') goto LAB_080199f8;
  if (((DAT_200010dc != '\x05') || (DAT_20001555 == '\0')) && (iVar3 = FUN_08000ed0(), iVar3 == 0))
  {
    FUN_0800da6c();
  }
  if ((DAT_20000f2d != '\0') && (-1 < (int)((uint)_DAT_20000fc4 << 0x1f))) {
    FUN_0800d234();
  }
  bVar11 = DAT_20000f98;
  if (DAT_20000fd2 != '\0') {
    DAT_20000fd2 = '\0';
    FUN_08001b58();
  }
  if (bVar11 != 0) {
    FUN_0800b0e8();
  }
  cVar10 = DAT_200010dc;
  if (DAT_200010dc == '\x01') {
    if ((DAT_20000f96 != '\0') &&
       (cVar1 = DAT_20000f96 + -1, bVar15 = DAT_20000f96 == '\x01', DAT_20000f96 = cVar1, bVar15)) {
      FUN_0800f7d0();
      DAT_20000f98 = 1;
      DAT_20000fd2 = cVar10;
    }
    if ((DAT_20000f97 != '\0') &&
       (cVar10 = DAT_20000f97 + -1, bVar15 = DAT_20000f97 == '\x01', DAT_20000f97 = cVar10, bVar15))
    {
      FUN_08015048();
      FUN_0800f7d0(0);
      DAT_20000fc6 = cVar10;
      FUN_080013b4(0);
      DAT_20000fd2 = '\x01';
      DAT_20000f98 = 1;
    }
  }
  iVar3 = FUN_08000ed0();
  bVar11 = DAT_200010ee;
  if (iVar3 == 0) goto LAB_08019448;
  if (DAT_20000fd1 != '\0') {
    DAT_20000fd1 = DAT_20000fd1 + -1;
    goto LAB_08019448;
  }
  if (DAT_200010ec != '\0') goto LAB_08019448;
  if (DAT_200010ee != 0) {
    if (DAT_200010ee == 1) {
      iVar3 = FUN_0800432c(&stack0x00000038,&stack0x00000028);
      if (iVar3 == 0) goto LAB_08019448;
      FUN_08000698(0x30,0);
      if (iVar3 == 2) {
        iVar3 = FUN_08000f48(in_stack_00000038);
        if (iVar3 != 0xff) {
          DAT_200010ee = 2;
          DAT_200010e1 = (byte)iVar3;
          DAT_200010e2 = 2;
          DAT_200010e3 = bVar11;
          DAT_20000f98 = bVar11;
LAB_08019804:
          puVar8 = &DAT_20000f9e;
          if (DAT_20000f9e == '\0') {
            FUN_08001b80(2);
            goto LAB_08019448;
          }
          uVar5 = 0;
          goto LAB_080197ee;
        }
      }
      else if ((iVar3 == 1) && (uVar4 = FUN_08000fa4(in_stack_00000028), uVar4 != 0xff)) {
        if ((DAT_200010e1 == uVar4) && (DAT_200010e2 == 1)) {
          DAT_200010e0 = DAT_200010e0 + 1;
          if (1 < DAT_200010e0) {
            DAT_200010ee = 2;
            DAT_200010e3 = DAT_200010e2;
            DAT_20000f98 = DAT_200010e2;
          }
        }
        else {
          DAT_200010e0 = 0;
        }
        DAT_200010e1 = (byte)uVar4;
        DAT_200010e2 = 1;
        if (1 < DAT_200010ee) goto LAB_08019804;
      }
      FUN_08000940(_DAT_200010e8);
      uVar5 = 0x15;
      puVar8 = &DAT_20000fd1;
    }
    else {
      puVar8 = &DAT_20000f9e;
      uVar5 = 0;
    }
LAB_080197ee:
    *puVar8 = uVar5;
    goto LAB_08019448;
  }
  uVar4 = FUN_08004040(0xd);
  if ((int)(uVar4 << 0x10) < 0) goto LAB_08019448;
  uVar14 = FUN_08004040(0xe);
  uVar14 = (uVar4 & 0x7ff) << 0x10 | uVar14;
  if (uVar14 - 1200000 < 0x7ad5501) {
    if (DAT_200010f0 == '\x01') {
LAB_08019724:
      if (27999999 < uVar14) goto LAB_08019798;
    }
    else {
      if (DAT_200010f0 != '\x02') {
        if (DAT_200010f0 != '\0') goto LAB_08019728;
        if (DAT_200010ef == 0) goto LAB_08019724;
      }
      if (uVar14 < 28000000) goto LAB_08019798;
    }
LAB_08019728:
    uVar4 = (int)(uVar14 - _DAT_200010e8) >> 0x1f;
    bVar11 = 0;
    if ((int)((uVar14 - _DAT_200010e8) + uVar4 ^ uVar4) < 100) {
      bVar11 = DAT_200010e0 + 1;
    }
    DAT_200010e0 = bVar11;
    _DAT_200010e8 = uVar14;
    FUN_08000922();
    if (bVar11 < 3) goto LAB_080197a6;
    FUN_080007cc(uVar14);
    FUN_08000940(uVar14);
    DAT_200010e1 = 0xff;
    DAT_200010e2 = 0xff;
    DAT_200010e0 = 0;
    DAT_200010e3 = 0;
    DAT_200010df = '\0';
    DAT_200010ee = 1;
    if (DAT_20000f9e == '\0') {
      FUN_08001b80(2);
    }
    DAT_20000f98 = 1;
  }
  else {
LAB_08019798:
    DAT_200010e0 = 0;
    FUN_08000922();
    FUN_08003b24();
LAB_080197a6:
    FUN_08000930();
  }
  DAT_20000fd1 = '\x15';
LAB_08019448:
  if (DAT_20001034 != '\0') {
    iVar3 = FUN_08000134('\x12' - DAT_20001034,3);
    if (iVar3 << 0x1f < 0) {
      _DAT_50000828 = 0x2000;
    }
    else {
      _DAT_50000818 = 0x2000;
    }
    DAT_20001034 = DAT_20001034 + -1;
    if (DAT_20001034 == '\0') {
      _DAT_50000828 = 0x2000;
    }
  }
  cVar10 = DAT_20000f7e;
  iVar3 = FUN_08000c0c();
  unaff_r6 = &DAT_20000dd0;
  if (DAT_20000fce == 0) {
    if (iVar3 == 0 || cVar10 != '\0') {
      DAT_20000fcf = 0;
      if (DAT_20000594 != '\0') {
        FUN_08013190();
      }
    }
    else {
      DAT_20000fcf = DAT_20000fcf + 1;
      if (2 < DAT_20000fcf) {
        DAT_20000fcf = DAT_20000fce;
        DAT_20000fdc = DAT_20000fce;
        DAT_20000fce = 1;
        DAT_20001035 = DAT_20000ddd;
        FUN_08015224(0x10);
      }
    }
  }
  else if (iVar3 == 0 || cVar10 != '\0') {
    DAT_20000fcf = DAT_20000fcf + 1;
    if ((2 < DAT_20000fcf) || (cVar10 != '\0')) {
      DAT_20000fcf = 0;
      FUN_08015224(0x10,0,0);
      DAT_20000fce = 0;
      if (DAT_200000c3 != '\x13') {
        DAT_20000fa4 = 1;
      }
      FUN_08003fd8();
    }
  }
  else {
    DAT_20000fcf = 0;
  }
  puVar8 = (undefined1 *)FUN_080009d8();
  if (puVar8 != (undefined1 *)0x13) {
    DAT_20000fdc = 0;
  }
  puVar13 = (undefined1 *)(uint)DAT_200000c2;
  if (puVar8 == puVar13) {
    _DAT_2000153c = _DAT_2000153c + 1;
    if (_DAT_2000153c == 2) {
      unaff_r5 = &DAT_200000c3;
      if (puVar8 != (undefined1 *)0x13) goto LAB_08019b38;
      if (DAT_200000c3 == '\x13') goto LAB_080199a6;
      FUN_08015224(DAT_200000c3,0,DAT_20000fcc);
      DAT_200000c3 = '\x13';
      goto LAB_080199a6;
    }
    if ((0x27 < _DAT_2000153c) && (puVar8 != (undefined1 *)0x13)) {
      if (_DAT_2000153c == 0x28) {
        if (puVar8 != (undefined1 *)0x10) {
          DAT_20000fcc = '\x01';
          FUN_08015224(puVar8,1,1);
        }
      }
      else if ((puVar8 == (undefined1 *)0xf) && (_DAT_2000153c == 100)) {
        DAT_20000fcd = 1;
        FUN_08015224(0xf,1,1);
        DAT_20000fcd = 0;
      }
      else {
        bVar15 = false;
        if ((DAT_2000103b != 0) && ((DAT_2000104a == '\0' && (DAT_20001041 != '\x04')))) {
          bVar15 = ((uint)puVar13 & 0xfffffffd) == 4;
        }
        uVar4 = 0;
        if (((DAT_20000d3a == '\x01') && (DAT_20000f1e != '\0')) && (puVar13 < (undefined1 *)0x9)) {
          uVar4 = 0x154U >> (int)puVar13 & 1;
        }
        if ((puVar13 + -0xb < (undefined1 *)0x2) || (uVar4 != 0 || bVar15)) {
          DAT_20000fcc = '\x01';
          uVar9 = 8;
          if (bVar15) {
            uVar9 = 0x10;
          }
          FUN_08000240(_DAT_2000153c,uVar9);
          if (extraout_r1 == 0) {
            FUN_08015224(puVar13,1);
          }
        }
        if (_DAT_2000153c == 0xffff) {
          _DAT_2000153c = 0x29;
        }
      }
    }
  }
  else {
    if ((puVar13 != (undefined1 *)0x13) && (puVar8 != (undefined1 *)0x13)) {
      FUN_08015224(DAT_200000c3,0,DAT_20000fcc);
    }
    _DAT_2000153c = 0;
    DAT_200000c2 = (byte)puVar8;
  }
  do {
    cVar10 = unaff_r6[0x40];
    unaff_r5 = (undefined1 *)(uint)DAT_2000110e;
    if (((((cVar10 == '\x10') || (unaff_r6[0x41] == '\x10')) || (unaff_r6[0x42] == '\x10')) ||
        (unaff_r6[0x43] == '\x10')) && (*(char *)(_DAT_20000f08 + 0x32) == '\x03')) {
      uVar4 = FUN_08000c0c();
      if ((cVar10 == '\x10') || (unaff_r6[0x41] == '\x10')) {
        uVar14 = _DAT_50000410 >> 0xf;
LAB_08019cbc:
        uVar14 = ~uVar14 & 1;
      }
      else if ((unaff_r6[0x42] == '\x10') || (uVar14 = 0, unaff_r6[0x43] == '\x10')) {
        uVar14 = _DAT_50000410 >> 0xe;
        goto LAB_08019cbc;
      }
      if (DAT_20001108 == uVar4) {
LAB_08019cca:
        DAT_20001107 = 0;
      }
      else {
        DAT_20001107 = DAT_20001107 + 1;
        if (1 < DAT_20001107) {
          DAT_20001108 = (byte)uVar4;
          goto LAB_08019cca;
        }
      }
      unaff_r6 = (undefined1 *)(uint)DAT_20001108;
      if (DAT_20001106 == uVar14) {
LAB_08019cdc:
        DAT_20001105 = 0;
      }
      else {
        DAT_20001105 = DAT_20001105 + 1;
        if (1 < DAT_20001105) {
          DAT_20001106 = (byte)uVar14;
          goto LAB_08019cdc;
        }
      }
      bVar11 = DAT_20001106;
      if (unaff_r5 == (undefined1 *)0x1) {
        unaff_r5 = (undefined1 *)0x0;
        DAT_20000f97 = '\0';
        FUN_080008fc();
        _DAT_2000110c = _DAT_2000110c + 1;
        if (_DAT_2000110a <= _DAT_2000110c) {
          _DAT_2000110c = 0;
          _DAT_2000110a = FUN_08000248(_DAT_200000b0 + 5,10);
          DAT_2000110e = 2;
          FUN_080037a8();
        }
      }
      else if (unaff_r5 == (undefined1 *)0x2) {
        DAT_20000f97 = '\0';
        FUN_080008ec();
        unaff_r5 = &DAT_2000110c;
        _DAT_2000110c = _DAT_2000110c + 1;
        if (_DAT_2000110a <= _DAT_2000110c) {
          if (unaff_r6 == (undefined1 *)0x0) {
            if (bVar11 == 0) {
              if (DAT_200010dc == '\x01') {
                DAT_20000f97 = 'P';
              }
              _DAT_2000110c = 0;
              DAT_2000110e = 0;
              goto LAB_080199f8;
            }
          }
          else if (bVar11 != 0) {
            bVar11 = DAT_20001109 ^ 1;
          }
          DAT_20001109 = bVar11;
          sVar2 = FUN_08000248(_DAT_200000b0 + 5,10);
          sVar7 = 1;
          if (bVar11 != 0) {
            sVar7 = 3;
          }
          _DAT_2000110a = sVar2 * sVar7;
          goto LAB_08019d6a;
        }
      }
      else if (unaff_r5 == (undefined1 *)0x0) {
        if (unaff_r6 == (undefined1 *)0x0) {
          if (DAT_20001106 == 0) goto LAB_080199f8;
LAB_08019cfa:
          unaff_r5 = (undefined1 *)((uint)unaff_r6 ^ 1);
        }
        else if (DAT_20001106 != 0) goto LAB_08019cfa;
        sVar7 = 1;
        DAT_20001109 = (byte)unaff_r5 & 1;
        sVar2 = FUN_08000248(_DAT_200000b0 + 5,10);
        if (unaff_r5 != (undefined1 *)0x0) {
          sVar7 = 3;
        }
        _DAT_2000110a = sVar2 * sVar7;
LAB_08019d6a:
        _DAT_2000110c = 0;
        DAT_2000110e = 1;
        FUN_080037c8();
      }
    }
    else if (unaff_r5 != (undefined1 *)0x0) {
      FUN_080037a8();
      DAT_2000110e = 0;
      _DAT_2000110c = 0;
      _DAT_2000110a = 0;
    }
LAB_080199f8:
    puVar8 = &DAT_20000f7f;
    if (DAT_20000f7f == '\0') {
      FUN_08018e5a();
      puVar8 = extraout_r3;
    }
    *puVar8 = 0;
    iVar3 = _DAT_20000f0c;
    bVar11 = DAT_20001038;
    if ((DAT_20001038 != 0) && (bVar11 = DAT_20001039 + 1, 0x77 < (byte)(DAT_20001039 + 1))) {
      DAT_20001039 = 0;
      DAT_20001038 = 0;
      DAT_20000fd2 = '\x01';
      bVar11 = DAT_20001039;
    }
    DAT_20001039 = bVar11;
    bVar11 = DAT_2000103b;
    if ((DAT_2000103b != 0) && (bVar11 = DAT_20001040 + 1, 0x77 < (byte)(DAT_20001040 + 1))) {
      DAT_20001040 = 0;
      DAT_2000103b = 0;
      DAT_20000fd2 = '\x01';
      bVar11 = DAT_20001040;
    }
    DAT_20001040 = bVar11;
    if ((DAT_20000faa != '\0') &&
       (cVar10 = DAT_20000faa + -1, bVar15 = DAT_20000faa == '\x01', DAT_20000faa = cVar10, bVar15))
    {
      DAT_20000fd2 = '\x01';
    }
    if ((DAT_20000f94 != '\0') &&
       (cVar10 = DAT_20000f94 + -1, bVar15 = DAT_20000f94 == '\x01', DAT_20000f94 = cVar10, bVar15))
    {
      unaff_r5 = &DAT_20000dcb;
      if ((*(ushort *)(_DAT_20000f0c + 0x1e) < 999) &&
         ((DAT_20000dcb - 1 < 3 && (FUN_0800c640(), DAT_200010dd == '\x02')))) {
        FUN_0800d5bc();
      }
      if ((DAT_20000dcb == 0) || (6 < *(ushort *)(iVar3 + 0x1e) - 999)) {
        FUN_080103ec();
      }
      else {
        FUN_08010d3c();
      }
    }
    if ((_DAT_20000fa2 == 0) ||
       (sVar2 = _DAT_20000fa2 + -1, bVar15 = _DAT_20000fa2 != 1, _DAT_20000fa2 = sVar2, bVar15)) {
      bVar15 = false;
    }
    else {
      bVar15 = DAT_20000d3a == '\x01';
    }
    iVar3 = FUN_08001b3c();
    if ((((((_DAT_20001558 != 0) && (DAT_20000d38 == '\0')) && (DAT_20000f9e == '\0')) &&
         ((DAT_20000d3a != '\x01' || ((iVar3 != 10 && (1 < iVar3 - 0xcU)))))) &&
        (sVar2 = _DAT_20001558 + -1, bVar16 = _DAT_20001558 == 1, _DAT_20001558 = sVar2, bVar16)) &&
       (DAT_20000df6 < 0x3d)) {
      FUN_080005b0();
    }
    cVar10 = DAT_200010dc;
    if (DAT_20000f9c == '\0') break;
    puVar8 = &DAT_200010b4;
    FUN_08002f44(&DAT_200010b4);
    if ((_DAT_200010bc < 0x1f5) && (_DAT_200010b4 <= _DAT_200010c6)) {
      FUN_08018e5a();
    }
    FUN_08000bf0();
LAB_08019b38:
    *unaff_r5 = (char)puVar8;
    FUN_08015224(puVar8,1,0);
LAB_080199a6:
    DAT_20000fcc = '\0';
  } while( true );
  uVar12 = _DAT_200010b6 + 1;
  _DAT_200010b6 = uVar12;
  if ((DAT_200010dc != '\x01') && ((uVar12 & 1) == 0)) {
    uVar4 = (uint)DAT_20000f9d;
    uVar14 = uVar4 + 1;
    DAT_20000f9d = (byte)uVar14;
    FUN_08002f44(&DAT_200010cc + uVar4 * 2);
    if (3 < (uVar14 & 0xff)) {
      DAT_20000f9d = (byte)uVar12 & 1;
    }
    FUN_08003cc0();
  }
  if (((uVar12 & 3) == 0) && ((DAT_200010d6 != '\0' || (DAT_20000f2e != '\0')))) {
    DAT_20000f98 = 1;
  }
  if (((DAT_20000f9e == '\0') && (DAT_20001130 == '\0')) && (iVar3 = FUN_08000ed0(), iVar3 == 0)) {
    bVar11 = DAT_20000f95;
    if (((DAT_20000e0c != '\0') && (DAT_20000f95 != 0)) &&
       ((DAT_20000d3a != '\x01' && (bVar11 = DAT_20000f95 - 1, DAT_20000f95 == 1)))) {
      DAT_20000de9 = DAT_20000f95;
      DAT_20000f98 = DAT_20000de9;
    }
    DAT_20000f95 = bVar11;
    if (bVar15) {
      _DAT_20000fa2 = 0;
      if ((DAT_20000d3a == '\x01') && ((iVar3 = FUN_08001b3c(), iVar3 == 10 || (iVar3 - 0xcU < 2))))
      {
        FUN_0800397c();
      }
      if (DAT_20000dcb != 0) {
        FUN_0800d5bc(2);
      }
      FUN_080005f4();
      DAT_20000dcb = 0;
      DAT_20000d38 = '\0';
      DAT_20000fd2 = '\x01';
      iVar3 = FUN_08000ed0();
      if (iVar3 == 0) {
        FUN_08001b80();
      }
    }
  }
  if (((DAT_20000fce == 0) && (DAT_20000f92 != '\0')) &&
     (DAT_20000f92 = DAT_20000f92 + -1, DAT_20000f92 == '\0')) {
    FUN_080013b4();
  }
  if (DAT_200010ba != '\0') {
    puVar6 = (undefined2 *)&DAT_200010d8;
    _DAT_200010d8 = _DAT_200010d8 + 1;
    if (cVar10 != '\x01') {
      if (0x1d < _DAT_200010d8) goto LAB_0801a054;
      if (((_DAT_200010d8 == 0x1d) && (DAT_200010d6 == '\0')) && (DAT_200010d5 == '\0')) {
        FUN_0800d5bc(4);
      }
    }
  }
LAB_08019fe4:
  iVar3 = FUN_08000ed0();
  if (((iVar3 == 0) || (DAT_200010ec != '\0')) || (1 < DAT_200010ee)) {
    if (DAT_20000f9e != '\0') {
      DAT_20000fd2 = '\x01';
    }
  }
  else {
    DAT_200010df = DAT_200010df + '\x01';
    DAT_20000fd2 = '\x01';
    if (((DAT_200010ee == 0 && DAT_200010f0 == '\0') && (DAT_200010ed == 0)) &&
       (DAT_200010de = DAT_200010de + 1, 2 < DAT_200010de)) {
      DAT_200010de = DAT_200010ed;
      DAT_200010ef = DAT_200010ef ^ 1;
      DAT_200010e0 = DAT_200010ed;
      _DAT_200010e8 = 0xffffffff;
      FUN_08000922();
      FUN_08003b24();
      FUN_08000930();
    }
  }
  if (DAT_20000d3a != '\0') {
    FUN_08018e5a();
  }
  iVar3 = FUN_080010c4();
  if (iVar3 == 0) {
    if (DAT_20000da8 == '\0') goto LAB_0801a0dc;
    DAT_20000da8 = '\0';
    DAT_20000fd2 = '\x01';
    iVar3 = FUN_080010c4();
    if (iVar3 == 0) goto LAB_0801a0dc;
  }
  if ((DAT_20001038 != 0) || (DAT_2000103b != 0)) goto LAB_0801a0dc;
  FUN_0800dcac(1);
  FUN_08018e5a();
  puVar6 = extraout_r2;
LAB_0801a054:
  *puVar6 = 0;
  if (DAT_200010d6 == '\0') {
    if (DAT_200010d5 == '\0') {
      FUN_0800d5bc(4);
    }
    if (DAT_200010d4 == '\0') {
      DAT_20000f9c = '\x01';
      FUN_0800f7d0(5);
      if (DAT_20000df6 < 0x3d) {
        FUN_080005b0();
      }
    }
  }
  goto LAB_08019fe4;
LAB_0801a0dc:
  cVar10 = DAT_20000f24;
  if (DAT_20000f24 == '\0') {
    FUN_08018e5a();
  }
  puVar8 = &DAT_20000db9;
  if (DAT_20000db9 != '\x02') {
    FUN_08018e5a();
    puVar8 = extraout_r3_00;
  }
  uVar4 = (uint)DAT_20000db8;
  if (8 < (int)uVar4) {
    *puVar8 = 0;
    FUN_08018e5a();
    do {
                    /* WARNING: Do nothing block with infinite loop */
    } while( true );
  }
  uVar9 = 1;
  if ((uVar4 & 1) != 0) goto LAB_0801a11c;
  if (cVar10 != '\x01') {
    FUN_0800078c(5,uVar4 & 1);
  }
switchD_0801a126_caseD_2:
  do {
    uVar4 = uVar4 + 1;
    DAT_20000db8 = (char)uVar4;
    FUN_08018e5a();
    uVar9 = extraout_r3_01;
LAB_0801a11c:
  } while ((cVar10 != '\x01') && (FUN_0800078c(5,uVar9), cVar10 != '\x03'));
  switch(uVar4) {
  case 1:
  case 3:
    uVar9 = 5;
    break;
  default:
    goto switchD_0801a126_caseD_2;
  case 5:
    uVar9 = 6;
    break;
  case 7:
    uVar9 = 7;
  }
  FUN_0800d5bc(uVar9);
  goto switchD_0801a126_caseD_2;
}

