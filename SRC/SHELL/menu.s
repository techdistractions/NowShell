/* Win1-compatible byte-flag menu resource. */
.section .data
.macro popup flags, label
.byte \flags
.asciz "\label"
.endm
.macro entry flags, id, label
.byte \flags
.word \id
.asciz "\label"
.endm
popup 0x10, File
entry 0,10,Open
entry 0,12,Rename
entry 0,13,Delete
entry 0,14,Mkdir
entry 0,15,Copy
entry 0,21,Move
entry 0,22,Rmdir
.byte 0,0,0,0
entry 0x80,18,Exit
popup 0x10, View
entry 0,16,Refresh
entry 0,19,Details
.byte 0,0,0,0
entry 0x80,23,Filter..
popup 0x10, Editor
entry 0,20,Edit
entry 0,24,Save
entry 0,28,Next
entry 0x80,25,Close
popup 0x90, Programs
entry 0x80,11,Run
