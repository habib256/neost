; Banc des lignes DWARF de NeoST : source vasm (syntaxe Motorola), recette dans build.sh.
	section	text
start:
	move.w	#$0700,$ff8240
	moveq	#0,d0
loop:
	addq.w	#1,d0
	move.w	d0,$ff8240
	bra.s	loop

	section	data
value:	dc.l	$12345678
