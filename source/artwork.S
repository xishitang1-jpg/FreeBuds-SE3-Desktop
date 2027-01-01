.section .rodata
.balign 16
.global card, digits, strip, icon
card: .incbin "card.raw"
digits: .incbin "digits.raw"
strip: .incbin "strip.raw"
icon: .incbin "icon.raw"
.global mark
mark: .incbin "mark.raw"
.section .note.GNU-stack,"",@progbits
