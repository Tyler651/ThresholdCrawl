.code
PUBLIC DirectionDone, CrawlDone, StopDone, ViewDone
RunDuration PROC
 push rbx
 sub rsp,32
 mov rbx,rdx
 movaps xmm0,xmm2
 call rcx
 add rsp,32
 pop rbx
 ret
RunDuration ENDP
RunRate PROC
 sub rsp,56
 movaps xmmword ptr [rsp+32],xmm7
 call rcx
 movaps xmm0,xmm7
 movaps xmm7,xmmword ptr [rsp+32]
 add rsp,56
 ret
RunRate ENDP
RunBlend PROC
 sub rsp,40
 call rcx
 movaps xmm0,xmm1
 add rsp,40
 ret
RunBlend ENDP
; CALL fragments need real shadow space, not a synthetic return address inside it.
; Enter by JMP with aligned RSP; the fixture's post-fragment JMP returns to *Done.
RunDirection PROC
 push rbx
 push rdi
 sub rsp,40
 mov rdi,rdx
 movaps xmm1,xmm2
 jmp rcx
DirectionDone LABEL NEAR
 mov eax,ebx
 add rsp,40
 pop rdi
 pop rbx
 ret
RunDirection ENDP
RunCrawlCall PROC
 sub rsp,56
 mov rax,rcx
 mov rcx,rdx
 mov rdx,r8
 movaps xmm2,xmm3
 xor r9d,r9d
 mov dword ptr [rsp+32],0
 mov byte ptr [rsp+40],1
 jmp rax
CrawlDone LABEL NEAR
 add rsp,56
 ret
RunCrawlCall ENDP
RunSpeed PROC
 push rbx
 sub rsp,32
 mov rbx,rdx
 call rcx
 add rsp,32
 pop rbx
 ret
RunSpeed ENDP
RunCrawlStop PROC
 sub rsp,40
 mov rax,rcx
 mov rcx,rdx
 movaps xmm1,xmm3
 jmp rax
StopDone LABEL NEAR
 add rsp,40
 ret
RunCrawlStop ENDP
RunViewCall PROC
 sub rsp,40
 mov rax,rcx
 mov rcx,rdx
 mov rdx,r8
 jmp rax
ViewDone LABEL NEAR
 add rsp,40
 ret
RunViewCall ENDP
END
