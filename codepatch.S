
codepatch.so:     file format elf64-x86-64


Disassembly of section .init:

0000000000001000 <_init>:
    1000:	f3 0f 1e fa          	endbr64 
    1004:	48 83 ec 08          	sub    $0x8,%rsp
    1008:	48 8b 05 d9 2f 00 00 	mov    0x2fd9(%rip),%rax        # 3fe8 <__gmon_start__>
    100f:	48 85 c0             	test   %rax,%rax
    1012:	74 02                	je     1016 <_init+0x16>
    1014:	ff d0                	callq  *%rax
    1016:	48 83 c4 08          	add    $0x8,%rsp
    101a:	c3                   	retq   

Disassembly of section .plt:

0000000000001020 <.plt>:
    1020:	ff 35 e2 2f 00 00    	pushq  0x2fe2(%rip)        # 4008 <_GLOBAL_OFFSET_TABLE_+0x8>
    1026:	ff 25 e4 2f 00 00    	jmpq   *0x2fe4(%rip)        # 4010 <_GLOBAL_OFFSET_TABLE_+0x10>
    102c:	0f 1f 40 00          	nopl   0x0(%rax)

0000000000001030 <raise@plt>:
    1030:	ff 25 e2 2f 00 00    	jmpq   *0x2fe2(%rip)        # 4018 <raise@GLIBC_2.2.5>
    1036:	68 00 00 00 00       	pushq  $0x0
    103b:	e9 e0 ff ff ff       	jmpq   1020 <.plt>

0000000000001040 <pre_handler@plt>:
    1040:	ff 25 da 2f 00 00    	jmpq   *0x2fda(%rip)        # 4020 <pre_handler@@Base+0x2ee7>
    1046:	68 01 00 00 00       	pushq  $0x1
    104b:	e9 d0 ff ff ff       	jmpq   1020 <.plt>

0000000000001050 <fprintf@plt>:
    1050:	ff 25 d2 2f 00 00    	jmpq   *0x2fd2(%rip)        # 4028 <fprintf@GLIBC_2.2.5>
    1056:	68 02 00 00 00       	pushq  $0x2
    105b:	e9 c0 ff ff ff       	jmpq   1020 <.plt>

0000000000001060 <post_handler@plt>:
    1060:	ff 25 ca 2f 00 00    	jmpq   *0x2fca(%rip)        # 4030 <post_handler@@Base+0x2ef0>
    1066:	68 03 00 00 00       	pushq  $0x3
    106b:	e9 b0 ff ff ff       	jmpq   1020 <.plt>

0000000000001070 <__cxa_finalize@plt>:
    1070:	ff 25 c2 2f 00 00    	jmpq   *0x2fc2(%rip)        # 4038 <__cxa_finalize@GLIBC_2.2.5>
    1076:	68 04 00 00 00       	pushq  $0x4
    107b:	e9 a0 ff ff ff       	jmpq   1020 <.plt>

Disassembly of section .text:

0000000000001080 <deregister_tm_clones>:
    1080:	48 8d 3d b9 2f 00 00 	lea    0x2fb9(%rip),%rdi        # 4040 <completed.0>
    1087:	48 8d 05 b2 2f 00 00 	lea    0x2fb2(%rip),%rax        # 4040 <completed.0>
    108e:	48 39 f8             	cmp    %rdi,%rax
    1091:	74 15                	je     10a8 <deregister_tm_clones+0x28>
    1093:	48 8b 05 3e 2f 00 00 	mov    0x2f3e(%rip),%rax        # 3fd8 <_ITM_deregisterTMCloneTable>
    109a:	48 85 c0             	test   %rax,%rax
    109d:	74 09                	je     10a8 <deregister_tm_clones+0x28>
    109f:	ff e0                	jmpq   *%rax
    10a1:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
    10a8:	c3                   	retq   
    10a9:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)

00000000000010b0 <register_tm_clones>:
    10b0:	48 8d 3d 89 2f 00 00 	lea    0x2f89(%rip),%rdi        # 4040 <completed.0>
    10b7:	48 8d 35 82 2f 00 00 	lea    0x2f82(%rip),%rsi        # 4040 <completed.0>
    10be:	48 29 fe             	sub    %rdi,%rsi
    10c1:	48 89 f0             	mov    %rsi,%rax
    10c4:	48 c1 ee 3f          	shr    $0x3f,%rsi
    10c8:	48 c1 f8 03          	sar    $0x3,%rax
    10cc:	48 01 c6             	add    %rax,%rsi
    10cf:	48 d1 fe             	sar    %rsi
    10d2:	74 14                	je     10e8 <register_tm_clones+0x38>
    10d4:	48 8b 05 15 2f 00 00 	mov    0x2f15(%rip),%rax        # 3ff0 <_ITM_registerTMCloneTable>
    10db:	48 85 c0             	test   %rax,%rax
    10de:	74 08                	je     10e8 <register_tm_clones+0x38>
    10e0:	ff e0                	jmpq   *%rax
    10e2:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
    10e8:	c3                   	retq   
    10e9:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)

00000000000010f0 <__do_global_dtors_aux>:
    10f0:	f3 0f 1e fa          	endbr64 
    10f4:	80 3d 45 2f 00 00 00 	cmpb   $0x0,0x2f45(%rip)        # 4040 <completed.0>
    10fb:	75 2b                	jne    1128 <__do_global_dtors_aux+0x38>
    10fd:	55                   	push   %rbp
    10fe:	48 83 3d f2 2e 00 00 	cmpq   $0x0,0x2ef2(%rip)        # 3ff8 <__cxa_finalize@GLIBC_2.2.5>
    1105:	00 
    1106:	48 89 e5             	mov    %rsp,%rbp
    1109:	74 0c                	je     1117 <__do_global_dtors_aux+0x27>
    110b:	48 8d 3d fe 2c 00 00 	lea    0x2cfe(%rip),%rdi        # 3e10 <__dso_handle>
    1112:	e8 59 ff ff ff       	callq  1070 <__cxa_finalize@plt>
    1117:	e8 64 ff ff ff       	callq  1080 <deregister_tm_clones>
    111c:	c6 05 1d 2f 00 00 01 	movb   $0x1,0x2f1d(%rip)        # 4040 <completed.0>
    1123:	5d                   	pop    %rbp
    1124:	c3                   	retq   
    1125:	0f 1f 00             	nopl   (%rax)
    1128:	c3                   	retq   
    1129:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)

0000000000001130 <frame_dummy>:
    1130:	f3 0f 1e fa          	endbr64 
    1134:	e9 77 ff ff ff       	jmpq   10b0 <register_tm_clones>

0000000000001139 <pre_handler>:
    1139:	55                   	push   %rbp
    113a:	48 89 e5             	mov    %rsp,%rbp
    113d:	90                   	nop
    113e:	5d                   	pop    %rbp
    113f:	c3                   	retq   

0000000000001140 <post_handler>:
    1140:	55                   	push   %rbp
    1141:	48 89 e5             	mov    %rsp,%rbp
    1144:	90                   	nop
    1145:	5d                   	pop    %rbp
    1146:	c3                   	retq   

0000000000001147 <func_nohook>:
    1147:	55                   	push   %rbp
    1148:	48 89 e5             	mov    %rsp,%rbp
    114b:	48 83 ec 10          	sub    $0x10,%rsp
    114f:	48 89 7d f8          	mov    %rdi,-0x8(%rbp)
    1153:	b8 00 00 00 00       	mov    $0x0,%eax
    1158:	e8 e3 fe ff ff       	callq  1040 <pre_handler@plt>
    115d:	48 8b 55 f8          	mov    -0x8(%rbp),%rdx
    1161:	b8 00 00 00 00       	mov    $0x0,%eax
    1166:	ff d2                	callq  *%rdx
    1168:	b8 00 00 00 00       	mov    $0x0,%eax
    116d:	e8 ee fe ff ff       	callq  1060 <post_handler@plt>
    1172:	90                   	nop
    1173:	c9                   	leaveq 
    1174:	c3                   	retq   

0000000000001175 <__cyg_profile_func_enter>:
    1175:	55                   	push   %rbp
    1176:	48 89 e5             	mov    %rsp,%rbp
    1179:	48 83 ec 10          	sub    $0x10,%rsp
    117d:	48 89 7d f8          	mov    %rdi,-0x8(%rbp)
    1181:	48 89 75 f0          	mov    %rsi,-0x10(%rbp)
    1185:	bf 05 00 00 00       	mov    $0x5,%edi
    118a:	e8 a1 fe ff ff       	callq  1030 <raise@plt>
    118f:	90                   	nop
    1190:	90                   	nop
    1191:	90                   	nop
    1192:	48 8b 05 47 2e 00 00 	mov    0x2e47(%rip),%rax        # 3fe0 <stdout@GLIBC_2.2.5>
    1199:	48 8b 00             	mov    (%rax),%rax
    119c:	48 8b 55 f8          	mov    -0x8(%rbp),%rdx
    11a0:	48 8d 0d 59 0e 00 00 	lea    0xe59(%rip),%rcx        # 2000 <_fini+0xdb4>
    11a7:	48 89 ce             	mov    %rcx,%rsi
    11aa:	48 89 c7             	mov    %rax,%rdi
    11ad:	b8 00 00 00 00       	mov    $0x0,%eax
    11b2:	e8 99 fe ff ff       	callq  1050 <fprintf@plt>
    11b7:	48 8b 05 22 2e 00 00 	mov    0x2e22(%rip),%rax        # 3fe0 <stdout@GLIBC_2.2.5>
    11be:	48 8b 00             	mov    (%rax),%rax
    11c1:	48 8b 55 f8          	mov    -0x8(%rbp),%rdx
    11c5:	48 8d 0d 44 0e 00 00 	lea    0xe44(%rip),%rcx        # 2010 <_fini+0xdc4>
    11cc:	48 89 ce             	mov    %rcx,%rsi
    11cf:	48 89 c7             	mov    %rax,%rdi
    11d2:	b8 00 00 00 00       	mov    $0x0,%eax
    11d7:	e8 74 fe ff ff       	callq  1050 <fprintf@plt>
    11dc:	48 8b 05 fd 2d 00 00 	mov    0x2dfd(%rip),%rax        # 3fe0 <stdout@GLIBC_2.2.5>
    11e3:	48 8b 00             	mov    (%rax),%rax
    11e6:	48 8b 55 f0          	mov    -0x10(%rbp),%rdx
    11ea:	48 8d 0d 1f 0e 00 00 	lea    0xe1f(%rip),%rcx        # 2010 <_fini+0xdc4>
    11f1:	48 89 ce             	mov    %rcx,%rsi
    11f4:	48 89 c7             	mov    %rax,%rdi
    11f7:	b8 00 00 00 00       	mov    $0x0,%eax
    11fc:	e8 4f fe ff ff       	callq  1050 <fprintf@plt>
    1201:	90                   	nop
    1202:	c9                   	leaveq 
    1203:	c3                   	retq   

0000000000001204 <__cyg_profile_func_exit>:
    1204:	55                   	push   %rbp
    1205:	48 89 e5             	mov    %rsp,%rbp
    1208:	48 83 ec 10          	sub    $0x10,%rsp
    120c:	48 89 7d f8          	mov    %rdi,-0x8(%rbp)
    1210:	48 89 75 f0          	mov    %rsi,-0x10(%rbp)
    1214:	bf 05 00 00 00       	mov    $0x5,%edi
    1219:	e8 12 fe ff ff       	callq  1030 <raise@plt>
    121e:	90                   	nop
    121f:	90                   	nop
    1220:	90                   	nop
    1221:	48 8b 05 b8 2d 00 00 	mov    0x2db8(%rip),%rax        # 3fe0 <stdout@GLIBC_2.2.5>
    1228:	48 8b 00             	mov    (%rax),%rax
    122b:	48 8b 55 f8          	mov    -0x8(%rbp),%rdx
    122f:	48 8d 0d eb 0d 00 00 	lea    0xdeb(%rip),%rcx        # 2021 <_fini+0xdd5>
    1236:	48 89 ce             	mov    %rcx,%rsi
    1239:	48 89 c7             	mov    %rax,%rdi
    123c:	b8 00 00 00 00       	mov    $0x0,%eax
    1241:	e8 0a fe ff ff       	callq  1050 <fprintf@plt>
    1246:	90                   	nop
    1247:	c9                   	leaveq 
    1248:	c3                   	retq   

Disassembly of section .fini:

000000000000124c <_fini>:
    124c:	f3 0f 1e fa          	endbr64 
    1250:	48 83 ec 08          	sub    $0x8,%rsp
    1254:	48 83 c4 08          	add    $0x8,%rsp
    1258:	c3                   	retq   
