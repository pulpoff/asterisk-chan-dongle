#include <stdio.h>
#include <string.h>

#include "pdu.h"
#include "mutils.h"

/* Synthetic SMS-DELIVER: empty SCA, PID 0, fixed timestamp, one 'A'. */
#define SCTS "42101000000000"
#define SMS(oa) "0000" oa "0000" SCTS "0141"
#define VALID(oa, sender) { SMS(oa), sender, STR_ENCODING_7BIT_HEX, "41" }
#define PART(n, data) "004007D0C462F3090008" SCTS "080500032A02" n data

static const struct {
	char *pdu;
	const char *sender;
	str_encoding_t encoding;
	const char *payload;
} cases[] = {
	VALID("07D0C462F309", "DEMO"),
	VALID("07D1C462F309", "DEMO"),
	/* One through eleven septets. Seven and eight occupy the same octets. */
	VALID("02D041", "A"),
	VALID("04D04126", "AL"),
	VALID("06D0412614", "ALP"),
	VALID("07D041261409", "ALPH"),
	VALID("09D04126141904", "ALPHA"),
	VALID("0BD041261419BC01", "ALPHA7"),
	VALID("0DD041261419BC5101", "ALPHA7T"),
	VALID("0ED041261419BC5101", "ALPHA7T@"),
	VALID("10D041261419BC518B53", "ALPHA7TES"),
	VALID("12D041261419BC518B532A", "ALPHA7TEST"),
	VALID("14D041261419BC518B536A0E", "ALPHA7TEST9"),
	VALID("12D0808000122101B7FB3F", "@£$Δ_¤¡Ääà"),
	VALID("14D08542A15028140A854201", "ééééééééééé"),
	VALID("12D01BCA06B5496D5E1B1E", "^{}\\["),
	VALID("0ED09BDEC6B7016ECA", "~]|€"),
	/* Non-zero fill bits must not produce an eighth character. */
	VALID("0DD041261419BC51FF", "ALPHA7T"),
	/* LF, CR, page break, double ESC, then an undefined extension. */
	VALID("12D0414563A3D86C364121", "A    AB"),
	VALID("05A12143F5", "12345"),
	VALID("0691214365", "+123456"),
	{ PART("01", "0041"), "DEMO", STR_ENCODING_UCS2_HEX, "0041" },
	{ PART("02", "0042"), "DEMO", STR_ENCODING_UCS2_HEX, "0042" },
	/* Invalid length, oversized address, bad hex, dangling ESC, truncated fields. */
	{ SMS("01D041"), NULL, 0, NULL },
	{ SMS("03D04100"), NULL, 0, NULL },
	{ SMS("16D00000000000000000000000"), NULL, 0, NULL },
	{ SMS("02D04Z"), NULL, 0, NULL },
	{ SMS("04D0C10D"), NULL, 0, NULL },
	{ "000007", NULL, 0, NULL },
	{ "000007D0C462F3", NULL, 0, NULL },
	{ "000007D0C462F309", NULL, 0, NULL },
	{ "000007D0C462F3090000" SCTS "01", NULL, 0, NULL },
};

#define OA_SIZE 32

static int check(unsigned i, size_t size, int expect_error)
{
	char oa[OA_SIZE + 1], *msg = NULL, *pdu = cases[i].pdu;
	str_encoding_t oa_enc, msg_enc;
	const char *err;

	memset(oa, '?', sizeof(oa));
	err = pdu_parse(&pdu, strlen(pdu) / 2 - 1, oa, size, &oa_enc, &msg, &msg_enc);
	if(oa[size] != '?')
		err = "write past the supplied buffer";
	else if(expect_error && err)
		return 0;
	else if(!expect_error && !err && oa_enc == STR_ENCODING_7BIT &&
	        msg_enc == cases[i].encoding && msg && msg == pdu &&
	        strcmp(msg, cases[i].payload) == 0 &&
	        memcmp(oa, cases[i].sender, strlen(cases[i].sender) + 1) == 0)
		return 0;

	fprintf(stderr, "FAIL case %u (buffer %zu): %s\n", i, size, err ? err : "unexpected result");
	return 1;
}

int main(void)
{
	unsigned i, failures = 0;
	for(i = 0; i < ITEMS_OF(cases); ++i)
	{
		failures += check(i, OA_SIZE, !cases[i].sender);
		if(cases[i].sender)
		{
			size_t len = strlen(cases[i].sender);
			failures += check(i, len + 1, 0);
			failures += check(i, len, 1);
		}
	}
	fprintf(stderr, "done %u PDUs: %u failed checks\n", i, failures);
	return failures != 0;
}
