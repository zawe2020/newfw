
/* WARNING: Function: __gnu_thumb1_case_uqi replaced with injection: switch8_r0 */
/* WARNING (jumptable): Removing unreachable block (ram,0x0800d694) */
/* WARNING: Removing unreachable block (ram,0x0800d694) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 FUN_0800d5bc(uint param_1,undefined4 param_2)

{
  char cVar1;
  bool bVar2;
  uint uVar3;
  int iVar4;
  uint local_20;
  undefined4 local_1c;
  
  local_20 = param_1;
  local_1c = param_2;
  if (((param_1 - 3 < 6) || (*(char *)(DAT_0800d75c + 0x1f) != '\0')) &&
     (cVar1 = *DAT_0800d760, (cVar1 - 2U & 0xfd) != 0)) {
    bVar2 = false;
    if ((*DAT_0800d764 != 0) && (bVar2 = false, *(char *)(*DAT_0800d764 + 0x32) == '\x04')) {
      FUN_0800d5a0(1);
      bVar2 = true;
    }
    _DAT_50000028 = 0x100;
    if ((cVar1 == '\x05') && (*DAT_0800d768 != '\0')) {
      FUN_080008ac();
    }
    FUN_0800060c(DAT_0800d76c);
    local_1c = FUN_08004040(0x71);
    uVar3 = param_1 - 1 & 0xff;
    local_20 = 0xdc;
    if (uVar3 < 8) {
      local_20 = (uint)*(ushort *)(uVar3 * 2 + DAT_0800d770);
    }
    if (param_1 - 5 < 3) {
      FUN_08000698(0x70,0x8100);
    }
    FUN_080008ec();
    FUN_08000898(3);
    FUN_08000698(0x70,0x9c00);
    FUN_08000698(0x30,0);
    FUN_08000698(0x30,DAT_0800d774);
    FUN_08000698(0x71,local_20 * DAT_0800d778 + 0x10000 >> 0x11);
    FUN_0800060c(2000);
    FUN_08000ef0();
    FUN_0800060c(DAT_0800d77c);
    switch(param_1) {
    default:
      FUN_080008fc();
      iVar4 = 500;
      break;
    case 5:
    case 6:
    case 7:
      FUN_080008fc();
      iVar4 = 0x1e;
      break;
    case 8:
      FUN_08003a60();
    case 2:
    case 4:
      FUN_08003a60();
    case 1:
      FUN_080008fc();
      iVar4 = 0x3c;
    }
    FUN_0800060c(iVar4 * 1000);
    FUN_080008ec();
    FUN_0800060c(DAT_0800d76c);
    _DAT_50000028 = 0x100;
    FUN_0800060c(DAT_0800d780);
    FUN_08000698(0x70,0);
    FUN_08000898(0);
    FUN_080008fc();
    FUN_08000698(0x30,0);
    FUN_08000698(0x30,DAT_0800d784);
    FUN_0800060c(DAT_0800d780);
    FUN_08000698(0x71,local_1c);
    if (bVar2) {
      FUN_08000898(0);
      FUN_08000698(0x30,0);
      FUN_08000698(0x3f,0);
    }
    if (*DAT_0800d788 != '\0') {
      FUN_08000ef0();
    }
    if (bVar2) {
      FUN_0800d5a0(0);
    }
    if ((cVar1 == '\x05') && (*DAT_0800d768 != '\0')) {
      FUN_0800090c();
    }
    *DAT_0800d78c = 200;
  }
  return CONCAT44(local_1c,local_20);
}


