extern jmpBack:QWORD
extern var:QWORD

.data
rbxcontent dq ?

.code 
function proc
	add eax, 1
	mov rbxcontent, rbx
	mov rbx, var
	mov [rbx], eax
	mov edx, [rbx]
	mov rbx, rbxcontent
	jmp jmpBack
function endp
end