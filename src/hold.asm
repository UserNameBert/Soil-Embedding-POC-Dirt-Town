; At this call site RBX identifies the current machine.
EXTERN scaleHold:PROC
.code
holdBridge PROC FRAME
 sub rsp, 28h
 .allocstack 28h
 .endprolog
 mov [rsp+20h], rbx
 call scaleHold
 add rsp, 28h
 ret
holdBridge ENDP
END
