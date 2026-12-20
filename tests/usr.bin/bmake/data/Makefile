WORDS=	one two three four
UPPER=	${WORDS:tu}
EVEN=	${WORDS:Mt*}

all: first second
	@echo all: ${.ALLSRC}

first:
	@echo first: ${UPPER}

second: first
	@echo second: ${EVEN} ${WORDS:[2]} ${WORDS:S/o/0/g}
.for w in ${WORDS:O}
	@echo for: ${w}
.endfor

.if ${WORDS:M*e*} == "one three"
COND=	yes
.else
COND=	no
.endif

cond:
	@echo cond: ${COND}

fail:
	@false
