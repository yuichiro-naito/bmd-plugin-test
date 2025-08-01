MK_DEBUG_FILES=	no
SHLIB=		bmdplugin_test
SHLIB_MAJOR=	1
CFLAGS+=	-I${LOCALBASE}/include -DLOCALBASE=\"${LOCALBASE}\"
LIBDIR=		$(LOCALBASE)/libexec/bmd
SRCS= 		test.c
MAN=

WARNS?=		6

.include "Makefile.inc"
.include <bsd.lib.mk>
