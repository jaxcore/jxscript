/* Adapted from @formatjs/intl-getcanonicallocales 4.0.0.
MIT License

Copyright (c) 2023 FormatJS

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

CLDR data: see LICENSE-UNICODE.txt. */
#ifdef JX_INTL_LOCALE
(function (createLocale, localeSlots, likelySubtag) {
#else
(function () {
#endif
"use strict";
// packages/ecma262-abstract/IsObject.js
function IsObject(value) {
	return value !== null && (typeof value === "object" || typeof value === "function" || typeof value === "undefined" && value !== void 0);
}
// packages/ecma262-abstract/intrinsics.js
const objectFrom = Object;
const mathMin = Math.min;
const mathMax = Math.max;
const mathTrunc = Math.trunc;
Number.isInteger;
Number.isFinite;
Number.isSafeInteger;
const TypeErrorConstructor$1 = TypeError;
const RangeErrorConstructor = RangeError;
const arrayApply = Reflect.apply;
const every = Array.prototype.every;
Array.prototype.some;
function arrayEvery(values, predicate) {
	return arrayApply(every, values, [predicate]);
}
const includes = Array.prototype.includes;
const indexOf$1 = Array.prototype.indexOf;
function arrayIncludes(values, search) {
	return arrayApply(includes, values, [search]);
}
function arrayIndexOf(values, search) {
	return arrayApply(indexOf$1, values, [search]);
}
const defineProperty$1 = Object.defineProperty;
function setDataProperty(target, key, value) {
	defineProperty$1(target, key, {
		__proto__: null,
		value,
		writable: true,
		enumerable: true,
		configurable: true
	});
}
// packages/ecma262-abstract/ToObject.js
/**
* https://tc39.es/ecma262/#sec-toobject
*/
function ToObject(arg) {
	if (arg === void 0 || arg === null) throw new TypeErrorConstructor$1("undefined/null cannot be converted to object");
	return objectFrom(arg);
}
// packages/intl-getcanonicallocales/appendToList.ts
function appendToList(list, ...values) {
	for (let index = 0; index < values.length; index++) setDataProperty(list, list.length, values[index]);
}
// packages/ecma262-abstract/ToString.js
const StringConstructor = String;
const TypeErrorConstructor = TypeError;
/**
* https://tc39.es/ecma262/#sec-tostring
*/
function ToString(o) {
	if (typeof o === "symbol") throw TypeErrorConstructor("Cannot convert a Symbol value to a string");
	return StringConstructor(o);
}
// node_modules/.aspect_rules_js/@formatjs_generated+cldr.core@0.0.0/node_modules/@formatjs_generated/cldr.core/aliases.js
const subdivisionAlias = {
	"cn11": "cnbj",
	"cn12": "cntj",
	"cn13": "cnhe",
	"cn14": "cnsx",
	"cn15": "cnmn",
	"cn21": "cnln",
	"cn22": "cnjl",
	"cn23": "cnhl",
	"cn31": "cnsh",
	"cn32": "cnjs",
	"cn33": "cnzj",
	"cn34": "cnah",
	"cn35": "cnfj",
	"cn36": "cnjx",
	"cn37": "cnsd",
	"cn41": "cnha",
	"cn42": "cnhb",
	"cn43": "cnhn",
	"cn44": "cngd",
	"cn45": "cngx",
	"cn46": "cnhi",
	"cn50": "cncq",
	"cn51": "cnsc",
	"cn52": "cngz",
	"cn53": "cnyn",
	"cn54": "cnxz",
	"cn61": "cnsn",
	"cn62": "cngs",
	"cn63": "cnqh",
	"cn64": "cnnx",
	"cn65": "cnxj",
	"cn71": "twzzzz",
	"cn91": "hkzzzz",
	"cn92": "mozzzz",
	"cz10a": "cz110",
	"cz10b": "cz111",
	"cz10c": "cz112",
	"cz10d": "cz113",
	"cz10e": "cz114",
	"cz10f": "cz115",
	"cz611": "cz663",
	"cz612": "cz632",
	"cz613": "cz633",
	"cz614": "cz634",
	"cz615": "cz635",
	"cz621": "cz641",
	"cz622": "cz642",
	"cz623": "cz643",
	"cz624": "cz644",
	"cz626": "cz646",
	"cz627": "cz647",
	"czjc": "cz31",
	"czjm": "cz64",
	"czka": "cz41",
	"czkr": "cz52",
	"czli": "cz51",
	"czmo": "cz80",
	"czol": "cz71",
	"czpa": "cz53",
	"czpl": "cz32",
	"czpr": "cz10",
	"czst": "cz20",
	"czus": "cz42",
	"czvy": "cz63",
	"czzl": "cz72",
	"fi01": "axzzzz",
	"fra": "frges",
	"frb": "frnaq",
	"frbl": "blzzzz",
	"frc": "frara",
	"frcp": "cpzzzz",
	"frd": "frbfc",
	"fre": "frbre",
	"frf": "frcvl",
	"frg": "frges",
	"frgf": "gfzzzz",
	"frgp": "gpzzzz",
	"frgua": "gpzzzz",
	"frh": "frcor",
	"fri": "frbfc",
	"frj": "fridf",
	"frk": "frocc",
	"frl": "frnaq",
	"frlre": "rezzzz",
	"frm": "frges",
	"frmay": "ytzzzz",
	"frmf": "mfzzzz",
	"frmq": "mqzzzz",
	"frn": "frocc",
	"frnc": "nczzzz",
	"fro": "frhdf",
	"frp": "frnor",
	"frpf": "pfzzzz",
	"frpm": "pmzzzz",
	"frq": "frnor",
	"frr": "frpdl",
	"frre": "rezzzz",
	"frs": "frhdf",
	"frt": "frnaq",
	"frtf": "tfzzzz",
	"fru": "frpac",
	"frv": "frara",
	"frwf": "wfzzzz",
	"fryt": "ytzzzz",
	"laxn": "laxs",
	"lud": "lucl",
	"lug": "luec",
	"lul": "luca",
	"mrnkc": "mr13",
	"nlaw": "awzzzz",
	"nlcw": "cwzzzz",
	"nlsx": "sxzzzz",
	"no23": "no50",
	"nzn": "nzauk",
	"nzs": "nzcan",
	"omba": "ombj",
	"omsh": "omsj",
	"plds": "pl02",
	"plkp": "pl04",
	"pllb": "pl08",
	"plld": "pl10",
	"pllu": "pl06",
	"plma": "pl12",
	"plmz": "pl14",
	"plop": "pl16",
	"plpd": "pl20",
	"plpk": "pl18",
	"plpm": "pl22",
	"plsk": "pl26",
	"plsl": "pl24",
	"plwn": "pl28",
	"plwp": "pl30",
	"plzp": "pl32",
	"shta": "tazzzz",
	"tteto": "tttob",
	"ttrcm": "ttmrc",
	"ttwto": "tttob",
	"twkhq": "twkhh",
	"twtnq": "twtnn",
	"twtpq": "twnwt",
	"twtxq": "twtxg",
	"usas": "aszzzz",
	"usgu": "guzzzz",
	"usmp": "mpzzzz",
	"uspr": "przzzz",
	"usum": "umzzzz",
	"usvi": "vizzzz"
};
const extensionAlias = {
	"t": {
		"d0": { "name": "charname" },
		"m0": {
			"beta-metsehaf": "betamets",
			"ies-jes": "iesjes",
			"names": "prprname",
			"tekie-alibekit": "tekieali"
		}
	},
	"u": {
		"ca": {
			"ethiopic-amete-alem": "ethioaa",
			"islamicc": "islamic-civil"
		},
		"kb": { "yes": "true" },
		"kc": { "yes": "true" },
		"kh": { "yes": "true" },
		"kk": { "yes": "true" },
		"kn": { "yes": "true" },
		"ks": {
			"primary": "level1",
			"tertiary": "level3"
		},
		"ms": { "imperial": "uksystem" },
		"tz": {
			"aqams": "aqmcm",
			"aukns": "auhba",
			"caffs": "cawnp",
			"camtr": "cator",
			"canpg": "cator",
			"capnt": "caiql",
			"cathu": "cator",
			"cayzf": "caedm",
			"cet": "bebru",
			"cnckg": "cnsha",
			"cnhrb": "cnsha",
			"cnkhg": "cnurc",
			"cuba": "cuhav",
			"eet": "grath",
			"egypt": "egcai",
			"eire": "iedub",
			"est": "papty",
			"factory": "unk",
			"gaza": "gazastrp",
			"gmt0": "gmt",
			"hongkong": "hkhkg",
			"hst": "ushnl",
			"iceland": "isrey",
			"iran": "irthr",
			"israel": "jeruslm",
			"jamaica": "jmkin",
			"japan": "jptyo",
			"libya": "lytip",
			"met": "bebru",
			"mncoq": "mnuln",
			"mst": "usphx",
			"mxstis": "mxtij",
			"navajo": "usden",
			"poland": "plwaw",
			"portugal": "ptlis",
			"prc": "cnsha",
			"roc": "twtpe",
			"rok": "krsel",
			"turkey": "trist",
			"uaozh": "uaiev",
			"uauzh": "uaiev",
			"uct": "utc",
			"umjon": "ushnl",
			"usnavajo": "usden",
			"wet": "ptlis",
			"zulu": "utc"
		}
	}
};
const languageAlias = {
	"aa-saaho": "ssy",
	"aam": "aas",
	"aar": "aa",
	"abk": "ab",
	"adp": "dz",
	"afr": "af",
	"agp": "apf",
	"ais": "ami",
	"ajp": "apc",
	"ajt": "aeb",
	"aju": "jrb",
	"aka": "ak",
	"alb": "sq",
	"als": "sq",
	"amh": "am",
	"ara": "ar",
	"arb": "ar",
	"arg": "an",
	"arm": "hy",
	"art-lojban": "jbo",
	"asd": "snz",
	"asm": "as",
	"aue": "ktz",
	"ava": "av",
	"ave": "ae",
	"aym": "ay",
	"ayr": "ay",
	"ayx": "nun",
	"aze": "az",
	"azj": "az",
	"bak": "ba",
	"bam": "bm",
	"baq": "eu",
	"baz": "nvo",
	"bcc": "bal",
	"bcl": "bik",
	"bel": "be",
	"ben": "bn",
	"bgm": "bcg",
	"bh": "bho",
	"bhk": "fbl",
	"bic": "bir",
	"bih": "bho",
	"bis": "bi",
	"bjd": "drl",
	"bjq": "bzc",
	"bkb": "ebk",
	"blg": "iba",
	"bod": "bo",
	"bos": "bs",
	"bre": "br",
	"btb": "beb",
	"bul": "bg",
	"bur": "my",
	"bxk": "luy",
	"bxr": "bua",
	"cat": "ca",
	"ccq": "rki",
	"cel-gaulish": "xtg",
	"ces": "cs",
	"cha": "ch",
	"che": "ce",
	"chi": "zh",
	"chu": "cu",
	"chv": "cv",
	"cjr": "mom",
	"cka": "cmr",
	"cld": "syr",
	"cls": "sa",
	"cmk": "xch",
	"cmn": "zh",
	"cnr": "sr-ME",
	"cor": "kw",
	"cos": "co",
	"coy": "pij",
	"cqu": "quh",
	"cre": "cr",
	"cwd": "cr",
	"cym": "cy",
	"cze": "cs",
	"daf": "dnj",
	"dan": "da",
	"dap": "njz",
	"dek": "sqm",
	"deu": "de",
	"dgo": "doi",
	"dhd": "mwr",
	"dik": "din",
	"diq": "zza",
	"dit": "dif",
	"div": "dv",
	"djl": "dze",
	"dkl": "aqd",
	"drh": "mn",
	"drr": "kzk",
	"drw": "fa-AF",
	"dud": "uth",
	"duj": "dwu",
	"dut": "nl",
	"dwl": "dbt",
	"dzo": "dz",
	"ekk": "et",
	"ell": "el",
	"elp": "amq",
	"emk": "man",
	"en-GB-oed": "en-GB-oxendict",
	"eng": "en",
	"epo": "eo",
	"esk": "ik",
	"est": "et",
	"eus": "eu",
	"ewe": "ee",
	"fao": "fo",
	"fas": "fa",
	"fij": "fj",
	"fin": "fi",
	"fra": "fr",
	"fre": "fr",
	"fry": "fy",
	"fuc": "ff",
	"ful": "ff",
	"gav": "dev",
	"gaz": "om",
	"gbc": "wny",
	"gbo": "grb",
	"geo": "ka",
	"ger": "de",
	"gfx": "vaj",
	"ggn": "gvr",
	"ggo": "esg",
	"ggr": "gtu",
	"gio": "aou",
	"gla": "gd",
	"gle": "ga",
	"glg": "gl",
	"gli": "kzk",
	"glv": "gv",
	"gno": "gon",
	"gom": "kok",
	"gre": "el",
	"grn": "gn",
	"gti": "nyc",
	"gug": "gn",
	"guj": "gu",
	"guv": "duz",
	"gya": "gba",
	"hat": "ht",
	"hau": "ha",
	"hbs": "sr-Latn",
	"hdn": "hai",
	"hea": "hmn",
	"heb": "he",
	"her": "hz",
	"him": "srx",
	"hin": "hi",
	"hmo": "ho",
	"hrr": "jal",
	"hrv": "hr",
	"hun": "hu",
	"hy-arevmda": "hyw",
	"hye": "hy",
	"i-ami": "ami",
	"i-bnn": "bnn",
	"i-default": "en-x-i-default",
	"i-enochian": "und-x-i-enochian",
	"i-hak": "hak",
	"i-klingon": "tlh",
	"i-lux": "lb",
	"i-mingo": "see-x-i-mingo",
	"i-navajo": "nv",
	"i-pwn": "pwn",
	"i-tao": "tao",
	"i-tay": "tay",
	"i-tsu": "tsu",
	"ibi": "opa",
	"ibo": "ig",
	"ice": "is",
	"ido": "io",
	"iii": "ii",
	"ike": "iu",
	"iku": "iu",
	"ile": "ie",
	"ill": "ilm",
	"ilw": "gal",
	"in": "id",
	"ina": "ia",
	"ind": "id",
	"ipk": "ik",
	"isl": "is",
	"ita": "it",
	"iw": "he",
	"izi": "eza",
	"jar": "jgk",
	"jav": "jv",
	"jeg": "oyb",
	"ji": "yi",
	"jpn": "ja",
	"jw": "jv",
	"kal": "kl",
	"kan": "kn",
	"kas": "ks",
	"kat": "ka",
	"kau": "kr",
	"kaz": "kk",
	"kdv": "zkd",
	"kgc": "tdf",
	"kgd": "ncq",
	"kgh": "kml",
	"kgm": "plu",
	"khk": "mn",
	"khm": "km",
	"kik": "ki",
	"kin": "rw",
	"kir": "ky",
	"kmr": "ku",
	"knc": "kr",
	"kng": "kg",
	"koj": "kwv",
	"kom": "kv",
	"kon": "kg",
	"kor": "ko",
	"kpp": "jkm",
	"kpv": "kv",
	"krm": "bmf",
	"ktr": "dtp",
	"kua": "kj",
	"kur": "ku",
	"kvs": "gdj",
	"kwq": "yam",
	"kxe": "tvd",
	"kxl": "kru",
	"kzh": "dgl",
	"kzj": "dtp",
	"kzt": "dtp",
	"lak": "ksp",
	"lao": "lo",
	"lat": "la",
	"lav": "lv",
	"lbk": "bnc",
	"leg": "enl",
	"lii": "raq",
	"lim": "li",
	"lin": "ln",
	"lit": "lt",
	"llo": "ngt",
	"lmm": "rmx",
	"ltz": "lb",
	"lub": "lu",
	"lug": "lg",
	"lvs": "lv",
	"mac": "mk",
	"mah": "mh",
	"mal": "ml",
	"mao": "mi",
	"mar": "mr",
	"may": "ms",
	"meg": "cir",
	"mgx": "jbk",
	"mhr": "chm",
	"mkd": "mk",
	"mlg": "mg",
	"mlt": "mt",
	"mnt": "wnn",
	"mo": "ro",
	"mof": "xnt",
	"mol": "ro",
	"mon": "mn",
	"mrd": "mgp",
	"mri": "mi",
	"msa": "ms",
	"mst": "mry",
	"mup": "raj",
	"mwd": "dmw",
	"mwj": "vaj",
	"mya": "my",
	"myd": "aog",
	"myt": "mry",
	"nad": "xny",
	"nau": "na",
	"nav": "nv",
	"nbf": "nru",
	"nbl": "nr",
	"nbx": "gll",
	"ncp": "kdz",
	"nde": "nd",
	"ndo": "ng",
	"nep": "ne",
	"nld": "nl",
	"nln": "azd",
	"nlr": "nrk",
	"nno": "nn",
	"nns": "nbr",
	"nnx": "ngv",
	"no-bok": "nb",
	"no-bokmal": "nb",
	"no-nyn": "nn",
	"no-nynorsk": "nn",
	"nob": "nb",
	"nom": "cbr",
	"noo": "dtd",
	"nor": "no",
	"npi": "ne",
	"nte": "eko",
	"nts": "pij",
	"nxu": "bpp",
	"nya": "ny",
	"oci": "oc",
	"ojg": "oj",
	"oji": "oj",
	"ori": "or",
	"orm": "om",
	"ory": "or",
	"oss": "os",
	"oun": "vaj",
	"pan": "pa",
	"pat": "kxr",
	"pbu": "ps",
	"pcr": "adx",
	"per": "fa",
	"pes": "fa",
	"pli": "pi",
	"plt": "mg",
	"pmc": "huw",
	"pmk": "crr",
	"pmu": "phr",
	"pnb": "lah",
	"pol": "pl",
	"por": "pt",
	"ppa": "bfy",
	"ppr": "lcq",
	"prp": "gu",
	"prs": "fa-AF",
	"pry": "prt",
	"pus": "ps",
	"puz": "pub",
	"que": "qu",
	"quz": "qu",
	"rmr": "emx",
	"rmy": "rom",
	"roh": "rm",
	"ron": "ro",
	"rum": "ro",
	"run": "rn",
	"rus": "ru",
	"sag": "sg",
	"san": "sa",
	"sap": "aqt",
	"sca": "hle",
	"scc": "sr",
	"scr": "hr",
	"sgl": "isk",
	"sgn-BE-FR": "sfb",
	"sgn-BE-NL": "vgt",
	"sgn-BR": "bzs",
	"sgn-CH-DE": "sgg",
	"sgn-CO": "csn",
	"sgn-DE": "gsg",
	"sgn-DK": "dsl",
	"sgn-ES": "ssp",
	"sgn-FR": "fsl",
	"sgn-GB": "bfi",
	"sgn-GR": "gss",
	"sgn-IE": "isg",
	"sgn-IT": "ise",
	"sgn-JP": "jsl",
	"sgn-MX": "mfs",
	"sgn-NI": "ncs",
	"sgn-NL": "dse",
	"sgn-NO": "nsi",
	"sgn-PT": "psr",
	"sgn-SE": "swl",
	"sgn-US": "ase",
	"sgn-ZA": "sfs",
	"sh": "sr-Latn",
	"shl": "mrh",
	"sin": "si",
	"skk": "oyb",
	"slk": "sk",
	"slo": "sk",
	"slv": "sl",
	"smd": "kmb",
	"sme": "se",
	"smo": "sm",
	"sna": "sn",
	"snb": "iba",
	"snd": "sd",
	"som": "so",
	"sot": "st",
	"spa": "es",
	"spy": "kln",
	"sqi": "sq",
	"src": "sc",
	"srd": "sc",
	"srp": "sr",
	"ssw": "ss",
	"sul": "sgd",
	"sum": "ulw",
	"sun": "su",
	"swa": "sw",
	"swc": "sw-CD",
	"swe": "sv",
	"swh": "sw",
	"szd": "umi",
	"tah": "ty",
	"tam": "ta",
	"tat": "tt",
	"tdu": "dtp",
	"tel": "te",
	"tgg": "bjp",
	"tgk": "tg",
	"tgl": "fil",
	"tha": "th",
	"thc": "tpo",
	"thw": "ola",
	"thx": "oyb",
	"tib": "bo",
	"tid": "itd",
	"tie": "ras",
	"tir": "ti",
	"tkk": "twm",
	"tl": "fil",
	"tlw": "weo",
	"tmk": "tdg",
	"tmp": "tyj",
	"tne": "kak",
	"tnf": "fa-AF",
	"ton": "to",
	"tpw": "tpn",
	"tsf": "taj",
	"tsn": "tn",
	"tso": "ts",
	"ttq": "tmh",
	"tuk": "tk",
	"tur": "tr",
	"tw": "ak",
	"twi": "ak",
	"uig": "ug",
	"ukr": "uk",
	"umu": "del",
	"und-aaland": "und-AX",
	"und-arevela": "und",
	"und-arevmda": "und",
	"und-bokmal": "und",
	"und-hakka": "und",
	"und-hepburn-heploc": "und-alalc97",
	"und-lojban": "und",
	"und-nynorsk": "und",
	"und-saaho": "und",
	"und-xiang": "und",
	"unp": "wro",
	"uok": "ema",
	"urd": "ur",
	"uzb": "uz",
	"uzn": "uz",
	"ven": "ve",
	"vie": "vi",
	"vol": "vo",
	"wel": "cy",
	"wgw": "wgb",
	"wit": "nol",
	"wiw": "nwo",
	"wln": "wa",
	"wol": "wo",
	"xba": "cax",
	"xho": "xh",
	"xia": "acn",
	"xkh": "waw",
	"xpe": "kpe",
	"xrq": "dmw",
	"xsj": "suj",
	"xsl": "den",
	"xss": "zko",
	"ybd": "rki",
	"ydd": "yi",
	"yen": "ynq",
	"yid": "yi",
	"yiy": "yrm",
	"yma": "lrr",
	"ymt": "mtm",
	"yol": "enm",
	"yor": "yo",
	"yos": "zom",
	"yuu": "yug",
	"zai": "zap",
	"zh-cmn": "zh",
	"zh-cmn-Hans": "zh-Hans",
	"zh-cmn-Hant": "zh-Hant",
	"zh-gan": "gan",
	"zh-guoyu": "zh",
	"zh-hakka": "hak",
	"zh-min": "nan-x-zh-min",
	"zh-min-nan": "nan",
	"zh-wuu": "wuu",
	"zh-xiang": "hsn",
	"zh-yue": "yue",
	"zha": "za",
	"zho": "zh",
	"zir": "scv",
	"zkb": "kjh",
	"zsm": "ms",
	"zul": "zu",
	"zyb": "za"
};
const territoryAlias = {
	"004": "AF",
	"008": "AL",
	"010": "AQ",
	"012": "DZ",
	"016": "AS",
	"020": "AD",
	"024": "AO",
	"028": "AG",
	"031": "AZ",
	"032": "AR",
	"036": "AU",
	"040": "AT",
	"044": "BS",
	"048": "BH",
	"050": "BD",
	"051": "AM",
	"052": "BB",
	"056": "BE",
	"060": "BM",
	"062": "034 143",
	"064": "BT",
	"068": "BO",
	"070": "BA",
	"072": "BW",
	"074": "BV",
	"076": "BR",
	"084": "BZ",
	"086": "IO",
	"090": "SB",
	"092": "VG",
	"096": "BN",
	"100": "BG",
	"104": "MM",
	"108": "BI",
	"112": "BY",
	"116": "KH",
	"120": "CM",
	"124": "CA",
	"132": "CV",
	"136": "KY",
	"140": "CF",
	"144": "LK",
	"148": "TD",
	"152": "CL",
	"156": "CN",
	"158": "TW",
	"162": "CX",
	"166": "CC",
	"170": "CO",
	"172": "RU AM AZ BY GE KG KZ MD TJ TM UA UZ",
	"174": "KM",
	"175": "YT",
	"178": "CG",
	"180": "CD",
	"184": "CK",
	"188": "CR",
	"191": "HR",
	"192": "CU",
	"196": "CY",
	"200": "CZ SK",
	"203": "CZ",
	"204": "BJ",
	"208": "DK",
	"212": "DM",
	"214": "DO",
	"218": "EC",
	"222": "SV",
	"226": "GQ",
	"230": "ET",
	"231": "ET",
	"232": "ER",
	"233": "EE",
	"234": "FO",
	"238": "FK",
	"239": "GS",
	"242": "FJ",
	"246": "FI",
	"248": "AX",
	"249": "FR",
	"250": "FR",
	"254": "GF",
	"258": "PF",
	"260": "TF",
	"262": "DJ",
	"266": "GA",
	"268": "GE",
	"270": "GM",
	"275": "PS",
	"276": "DE",
	"278": "DE",
	"280": "DE",
	"288": "GH",
	"292": "GI",
	"296": "KI",
	"300": "GR",
	"304": "GL",
	"308": "GD",
	"312": "GP",
	"316": "GU",
	"320": "GT",
	"324": "GN",
	"328": "GY",
	"332": "HT",
	"334": "HM",
	"336": "VA",
	"340": "HN",
	"344": "HK",
	"348": "HU",
	"352": "IS",
	"356": "IN",
	"360": "ID",
	"364": "IR",
	"368": "IQ",
	"372": "IE",
	"376": "IL",
	"380": "IT",
	"384": "CI",
	"388": "JM",
	"392": "JP",
	"398": "KZ",
	"400": "JO",
	"404": "KE",
	"408": "KP",
	"410": "KR",
	"414": "KW",
	"417": "KG",
	"418": "LA",
	"422": "LB",
	"426": "LS",
	"428": "LV",
	"430": "LR",
	"434": "LY",
	"438": "LI",
	"440": "LT",
	"442": "LU",
	"446": "MO",
	"450": "MG",
	"454": "MW",
	"458": "MY",
	"462": "MV",
	"466": "ML",
	"470": "MT",
	"474": "MQ",
	"478": "MR",
	"480": "MU",
	"484": "MX",
	"492": "MC",
	"496": "MN",
	"498": "MD",
	"499": "ME",
	"500": "MS",
	"504": "MA",
	"508": "MZ",
	"512": "OM",
	"516": "NA",
	"520": "NR",
	"524": "NP",
	"528": "NL",
	"530": "CW SX BQ",
	"531": "CW",
	"532": "CW SX BQ",
	"533": "AW",
	"534": "SX",
	"535": "BQ",
	"536": "SA IQ",
	"540": "NC",
	"548": "VU",
	"554": "NZ",
	"558": "NI",
	"562": "NE",
	"566": "NG",
	"570": "NU",
	"574": "NF",
	"578": "NO",
	"580": "MP",
	"581": "UM",
	"582": "FM MH MP PW",
	"583": "FM",
	"584": "MH",
	"585": "PW",
	"586": "PK",
	"591": "PA",
	"598": "PG",
	"600": "PY",
	"604": "PE",
	"608": "PH",
	"612": "PN",
	"616": "PL",
	"620": "PT",
	"624": "GW",
	"626": "TL",
	"630": "PR",
	"634": "QA",
	"638": "RE",
	"642": "RO",
	"643": "RU",
	"646": "RW",
	"652": "BL",
	"654": "SH",
	"659": "KN",
	"660": "AI",
	"662": "LC",
	"663": "MF",
	"666": "PM",
	"670": "VC",
	"674": "SM",
	"678": "ST",
	"682": "SA",
	"686": "SN",
	"688": "RS",
	"690": "SC",
	"694": "SL",
	"702": "SG",
	"703": "SK",
	"704": "VN",
	"705": "SI",
	"706": "SO",
	"710": "ZA",
	"716": "ZW",
	"720": "YE",
	"724": "ES",
	"728": "SS",
	"729": "SD",
	"732": "EH",
	"736": "SD",
	"740": "SR",
	"744": "SJ",
	"748": "SZ",
	"752": "SE",
	"756": "CH",
	"760": "SY",
	"762": "TJ",
	"764": "TH",
	"768": "TG",
	"772": "TK",
	"776": "TO",
	"780": "TT",
	"784": "AE",
	"788": "TN",
	"792": "TR",
	"795": "TM",
	"796": "TC",
	"798": "TV",
	"800": "UG",
	"804": "UA",
	"807": "MK",
	"810": "RU AM AZ BY EE GE KZ KG LV LT MD TJ TM UA UZ",
	"818": "EG",
	"826": "GB",
	"830": "JE GG",
	"831": "GG",
	"832": "JE",
	"833": "IM",
	"834": "TZ",
	"840": "US",
	"850": "VI",
	"854": "BF",
	"858": "UY",
	"860": "UZ",
	"862": "VE",
	"876": "WF",
	"882": "WS",
	"886": "YE",
	"887": "YE",
	"890": "RS ME SI HR MK BA",
	"891": "RS ME",
	"894": "ZM",
	"958": "AA",
	"959": "QM",
	"960": "QN",
	"962": "QP",
	"963": "QQ",
	"964": "QR",
	"965": "QS",
	"966": "QT",
	"967": "EU",
	"968": "QV",
	"969": "QW",
	"970": "QX",
	"971": "QY",
	"972": "QZ",
	"973": "XA",
	"974": "XB",
	"975": "XC",
	"976": "XD",
	"977": "XE",
	"978": "XF",
	"979": "XG",
	"980": "XH",
	"981": "XI",
	"982": "XJ",
	"983": "XK",
	"984": "XL",
	"985": "XM",
	"986": "XN",
	"987": "XO",
	"988": "XP",
	"989": "XQ",
	"990": "XR",
	"991": "XS",
	"992": "XT",
	"993": "XU",
	"994": "XV",
	"995": "XW",
	"996": "XX",
	"997": "XY",
	"998": "XZ",
	"999": "ZZ",
	"AAA": "AA",
	"ABW": "AW",
	"AFG": "AF",
	"AGO": "AO",
	"AIA": "AI",
	"ALA": "AX",
	"ALB": "AL",
	"AN": "CW SX BQ",
	"AND": "AD",
	"ANT": "CW SX BQ",
	"ARE": "AE",
	"ARG": "AR",
	"ARM": "AM",
	"ASC": "AC",
	"ASM": "AS",
	"ATA": "AQ",
	"ATF": "TF",
	"ATG": "AG",
	"AUS": "AU",
	"AUT": "AT",
	"AZE": "AZ",
	"BDI": "BI",
	"BEL": "BE",
	"BEN": "BJ",
	"BES": "BQ",
	"BFA": "BF",
	"BGD": "BD",
	"BGR": "BG",
	"BHR": "BH",
	"BHS": "BS",
	"BIH": "BA",
	"BLM": "BL",
	"BLR": "BY",
	"BLZ": "BZ",
	"BMU": "BM",
	"BOL": "BO",
	"BRA": "BR",
	"BRB": "BB",
	"BRN": "BN",
	"BTN": "BT",
	"BU": "MM",
	"BUR": "MM",
	"BVT": "BV",
	"BWA": "BW",
	"CAF": "CF",
	"CAN": "CA",
	"CCK": "CC",
	"CHE": "CH",
	"CHL": "CL",
	"CHN": "CN",
	"CIV": "CI",
	"CMR": "CM",
	"COD": "CD",
	"COG": "CG",
	"COK": "CK",
	"COL": "CO",
	"COM": "KM",
	"CPT": "CP",
	"CPV": "CV",
	"CRI": "CR",
	"CS": "RS ME",
	"CT": "KI",
	"CUB": "CU",
	"CUW": "CW",
	"CXR": "CX",
	"CYM": "KY",
	"CYP": "CY",
	"CZE": "CZ",
	"DD": "DE",
	"DDR": "DE",
	"DEU": "DE",
	"DGA": "DG",
	"DJI": "DJ",
	"DMA": "DM",
	"DNK": "DK",
	"DOM": "DO",
	"DY": "BJ",
	"DZA": "DZ",
	"ECU": "EC",
	"EGY": "EG",
	"ERI": "ER",
	"ESH": "EH",
	"ESP": "ES",
	"EST": "EE",
	"ETH": "ET",
	"FIN": "FI",
	"FJI": "FJ",
	"FLK": "FK",
	"FQ": "AQ TF",
	"FRA": "FR",
	"FRO": "FO",
	"FSM": "FM",
	"FX": "FR",
	"FXX": "FR",
	"GAB": "GA",
	"GBR": "GB",
	"GEO": "GE",
	"GGY": "GG",
	"GHA": "GH",
	"GIB": "GI",
	"GIN": "GN",
	"GLP": "GP",
	"GMB": "GM",
	"GNB": "GW",
	"GNQ": "GQ",
	"GRC": "GR",
	"GRD": "GD",
	"GRL": "GL",
	"GTM": "GT",
	"GUF": "GF",
	"GUM": "GU",
	"GUY": "GY",
	"HKG": "HK",
	"HMD": "HM",
	"HND": "HN",
	"HRV": "HR",
	"HTI": "HT",
	"HUN": "HU",
	"HV": "BF",
	"IDN": "ID",
	"IMN": "IM",
	"IND": "IN",
	"IOT": "IO",
	"IRL": "IE",
	"IRN": "IR",
	"IRQ": "IQ",
	"ISL": "IS",
	"ISR": "IL",
	"ITA": "IT",
	"JAM": "JM",
	"JEY": "JE",
	"JOR": "JO",
	"JPN": "JP",
	"JT": "UM",
	"KAZ": "KZ",
	"KEN": "KE",
	"KGZ": "KG",
	"KHM": "KH",
	"KIR": "KI",
	"KNA": "KN",
	"KOR": "KR",
	"KWT": "KW",
	"LAO": "LA",
	"LBN": "LB",
	"LBR": "LR",
	"LBY": "LY",
	"LCA": "LC",
	"LIE": "LI",
	"LKA": "LK",
	"LSO": "LS",
	"LTU": "LT",
	"LUX": "LU",
	"LVA": "LV",
	"MAC": "MO",
	"MAF": "MF",
	"MAR": "MA",
	"MCO": "MC",
	"MDA": "MD",
	"MDG": "MG",
	"MDV": "MV",
	"MEX": "MX",
	"MHL": "MH",
	"MI": "UM",
	"MKD": "MK",
	"MLI": "ML",
	"MLT": "MT",
	"MMR": "MM",
	"MNE": "ME",
	"MNG": "MN",
	"MNP": "MP",
	"MOZ": "MZ",
	"MRT": "MR",
	"MSR": "MS",
	"MTQ": "MQ",
	"MUS": "MU",
	"MWI": "MW",
	"MYS": "MY",
	"MYT": "YT",
	"NAM": "NA",
	"NCL": "NC",
	"NER": "NE",
	"NFK": "NF",
	"NGA": "NG",
	"NH": "VU",
	"NIC": "NI",
	"NIU": "NU",
	"NLD": "NL",
	"NOR": "NO",
	"NPL": "NP",
	"NQ": "AQ",
	"NRU": "NR",
	"NT": "SA IQ",
	"NTZ": "SA IQ",
	"NZL": "NZ",
	"OMN": "OM",
	"PAK": "PK",
	"PAN": "PA",
	"PC": "FM MH MP PW",
	"PCN": "PN",
	"PER": "PE",
	"PHL": "PH",
	"PLW": "PW",
	"PNG": "PG",
	"POL": "PL",
	"PRI": "PR",
	"PRK": "KP",
	"PRT": "PT",
	"PRY": "PY",
	"PSE": "PS",
	"PU": "UM",
	"PYF": "PF",
	"PZ": "PA",
	"QAT": "QA",
	"QMM": "QM",
	"QNN": "QN",
	"QPP": "QP",
	"QQQ": "QQ",
	"QRR": "QR",
	"QSS": "QS",
	"QTT": "QT",
	"QU": "EU",
	"QUU": "EU",
	"QVV": "QV",
	"QWW": "QW",
	"QXX": "QX",
	"QYY": "QY",
	"QZZ": "QZ",
	"REU": "RE",
	"RH": "ZW",
	"ROU": "RO",
	"RUS": "RU",
	"RWA": "RW",
	"SAU": "SA",
	"SCG": "RS ME",
	"SDN": "SD",
	"SEN": "SN",
	"SGP": "SG",
	"SGS": "GS",
	"SHN": "SH",
	"SJM": "SJ",
	"SLB": "SB",
	"SLE": "SL",
	"SLV": "SV",
	"SMR": "SM",
	"SOM": "SO",
	"SPM": "PM",
	"SRB": "RS",
	"SSD": "SS",
	"STP": "ST",
	"SU": "RU AM AZ BY EE GE KZ KG LV LT MD TJ TM UA UZ",
	"SUN": "RU AM AZ BY EE GE KZ KG LV LT MD TJ TM UA UZ",
	"SUR": "SR",
	"SVK": "SK",
	"SVN": "SI",
	"SWE": "SE",
	"SWZ": "SZ",
	"SXM": "SX",
	"SYC": "SC",
	"SYR": "SY",
	"TAA": "TA",
	"TCA": "TC",
	"TCD": "TD",
	"TGO": "TG",
	"THA": "TH",
	"TJK": "TJ",
	"TKL": "TK",
	"TKM": "TM",
	"TLS": "TL",
	"TMP": "TL",
	"TON": "TO",
	"TP": "TL",
	"TTO": "TT",
	"TUN": "TN",
	"TUR": "TR",
	"TUV": "TV",
	"TWN": "TW",
	"TZA": "TZ",
	"UGA": "UG",
	"UK": "GB",
	"UKR": "UA",
	"UMI": "UM",
	"URY": "UY",
	"USA": "US",
	"UZB": "UZ",
	"VAT": "VA",
	"VCT": "VC",
	"VD": "VN",
	"VEN": "VE",
	"VGB": "VG",
	"VIR": "VI",
	"VNM": "VN",
	"VUT": "VU",
	"WK": "UM",
	"WLF": "WF",
	"WSM": "WS",
	"XAA": "XA",
	"XBB": "XB",
	"XCC": "XC",
	"XDD": "XD",
	"XEE": "XE",
	"XFF": "XF",
	"XGG": "XG",
	"XHH": "XH",
	"XII": "XI",
	"XJJ": "XJ",
	"XKK": "XK",
	"XLL": "XL",
	"XMM": "XM",
	"XNN": "XN",
	"XOO": "XO",
	"XPP": "XP",
	"XQQ": "XQ",
	"XRR": "XR",
	"XSS": "XS",
	"XTT": "XT",
	"XUU": "XU",
	"XVV": "XV",
	"XWW": "XW",
	"XXX": "XX",
	"XYY": "XY",
	"XZZ": "XZ",
	"YD": "YE",
	"YEM": "YE",
	"YMD": "YE",
	"YU": "RS ME",
	"YUG": "RS ME",
	"ZAF": "ZA",
	"ZAR": "CD",
	"ZMB": "ZM",
	"ZR": "CD",
	"ZWE": "ZW",
	"ZZZ": "ZZ"
};
const scriptAlias = { "Qaai": "Zinh" };
const variantAlias = {
	"heploc": "alalc97",
	"polytoni": "polyton"
};
// packages/intl-getcanonicallocales/parser.ts
const lowerCase = Function.prototype.call.bind(String.prototype.toLowerCase);
const create$1 = Object.create;
const charCodeAt = Function.prototype.call.bind(String.prototype.charCodeAt);
const indexOf = Function.prototype.call.bind(String.prototype.indexOf);
const slice$1 = Function.prototype.call.bind(String.prototype.slice);
const shift = Function.prototype.call.bind(Array.prototype.shift);
const join = Function.prototype.call.bind(Array.prototype.join);
function splitSubtags(value, separator = "-") {
	const parts = [];
	let start = 0;
	let end = indexOf(value, separator, start);
	while (end !== -1) {
		appendToList(parts, slice$1(value, start, end));
		start = end + separator.length;
		end = indexOf(value, separator, start);
	}
	appendToList(parts, slice$1(value, start));
	return parts;
}
function isLetter(code) {
	return code >= 65 && code <= 90 || code >= 97 && code <= 122;
}
function isDigit(code) {
	return code >= 48 && code <= 57;
}
function isSubtag(value, min, max, digits = false) {
	if (value.length < min || value.length > max) return false;
	for (let i = 0; i < value.length; i++) {
		const code = charCodeAt(value, i);
		if (!isLetter(code) && !(digits && isDigit(code))) return false;
	}
	return true;
}
function isUnicodeKey(value) {
	return value.length === 2 && isSubtag(value, 2, 2, true) && isLetter(charCodeAt(value, 1));
}
function isTransformedKey(value) {
	return value.length === 2 && isLetter(charCodeAt(value, 0)) && isDigit(charCodeAt(value, 1));
}
function isUnicodeLanguageSubtag(lang) {
	return lang.length !== 4 && isSubtag(lang, 2, 8);
}
function isStructurallyValidLanguageTag(tag) {
	try {
		parseUnicodeLocaleId(tag);
	} catch {
		return false;
	}
	return true;
}
function isUnicodeRegionSubtag(region) {
	return isSubtag(region, 2, 2) || region.length === 3 && isDigit(charCodeAt(region, 0)) && isDigit(charCodeAt(region, 1)) && isDigit(charCodeAt(region, 2));
}
function isUnicodeScriptSubtag(script) {
	return isSubtag(script, 4, 4);
}
function isUnicodeVariantSubtag(variant) {
	return isSubtag(variant, 5, 8, true) || isSubtag(variant, 4, 4, true) && isDigit(charCodeAt(variant, 0));
}
function parseUnicodeLanguageId(chunks) {
	if (typeof chunks === "string") chunks = splitSubtags(chunks);
	const lang = shift(chunks);
	if (!lang) throw new RangeErrorConstructor("Missing unicode_language_subtag");
	if (lang === "root") return {
		lang: "root",
		variants: []
	};
	if (!isUnicodeLanguageSubtag(lang)) throw new RangeErrorConstructor("Malformed unicode_language_subtag");
	let script;
	if (chunks.length && isUnicodeScriptSubtag(chunks[0])) script = shift(chunks);
	let region;
	if (chunks.length && isUnicodeRegionSubtag(chunks[0])) region = shift(chunks);
	const variants = [];
	const seenVariants = create$1(null);
	while (chunks.length && isUnicodeVariantSubtag(chunks[0])) {
		const variant = shift(chunks);
		const key = lowerCase(variant);
		if (seenVariants[key]) throw new RangeErrorConstructor(`Duplicate variant "${variant}"`);
		seenVariants[key] = true;
		appendToList(variants, variant);
	}
	return {
		lang,
		script,
		region,
		variants
	};
}
function parseUnicodeExtension(chunks) {
	const keywords = [];
	let keyword;
	while (chunks.length && (keyword = parseKeyword(chunks))) appendToList(keywords, keyword);
	if (keywords.length) return {
		type: "u",
		keywords,
		attributes: []
	};
	const attributes = [];
	while (chunks.length && isSubtag(chunks[0], 3, 8, true)) appendToList(attributes, shift(chunks));
	while (chunks.length && (keyword = parseKeyword(chunks))) appendToList(keywords, keyword);
	if (keywords.length || attributes.length) return {
		type: "u",
		attributes,
		keywords
	};
	throw new RangeErrorConstructor("Malformed unicode_extension");
}
function parseKeyword(chunks) {
	let key;
	if (!isUnicodeKey(chunks[0])) return;
	key = shift(chunks);
	const type = [];
	while (chunks.length && isSubtag(chunks[0], 3, 8, true)) appendToList(type, shift(chunks));
	let value = "";
	if (type.length) value = join(type, "-");
	return [key, value];
}
function parseTransformedExtension(chunks) {
	let lang;
	if (chunks.length && isUnicodeLanguageSubtag(chunks[0])) lang = parseUnicodeLanguageId(chunks);
	const fields = [];
	while (chunks.length && isTransformedKey(chunks[0])) {
		const key = shift(chunks);
		const value = [];
		while (chunks.length && isSubtag(chunks[0], 3, 8, true)) appendToList(value, shift(chunks));
		if (!value.length) throw new RangeErrorConstructor(`Missing tvalue for tkey "${key}"`);
		appendToList(fields, [key, join(value, "-")]);
	}
	if (lang || fields.length) return {
		type: "t",
		fields,
		lang
	};
	throw new RangeErrorConstructor("Malformed transformed_extension");
}
function parsePuExtension(chunks) {
	const exts = [];
	while (chunks.length && isSubtag(chunks[0], 1, 8, true)) appendToList(exts, shift(chunks));
	if (exts.length) return {
		type: "x",
		value: join(exts, "-")
	};
	throw new RangeErrorConstructor("Malformed private_use_extension");
}
function parseOtherExtensionValue(chunks) {
	const exts = [];
	while (chunks.length && isSubtag(chunks[0], 2, 8, true)) appendToList(exts, shift(chunks));
	if (exts.length) return join(exts, "-");
	throw new RangeErrorConstructor("Missing extension value");
}
function parseExtensions(chunks) {
	if (!chunks.length) return { extensions: [] };
	const extensions = [];
	let unicodeExtension;
	let transformedExtension;
	let puExtension;
	const otherExtensionMap = create$1(null);
	do {
		const singleton = shift(chunks);
		if (!isSubtag(singleton, 1, 1, true)) throw new RangeErrorConstructor("Malformed extension type");
		const type = lowerCase(singleton);
		switch (type) {
			case "u":
				if (unicodeExtension) throw new RangeErrorConstructor("There can only be 1 -u- extension");
				unicodeExtension = parseUnicodeExtension(chunks);
				appendToList(extensions, unicodeExtension);
				break;
			case "t":
				if (transformedExtension) throw new RangeErrorConstructor("There can only be 1 -t- extension");
				transformedExtension = parseTransformedExtension(chunks);
				appendToList(extensions, transformedExtension);
				break;
			case "x":
				if (puExtension) throw new RangeErrorConstructor("There can only be 1 -x- extension");
				puExtension = parsePuExtension(chunks);
				appendToList(extensions, puExtension);
				break;
			default:
				if (type in otherExtensionMap) throw new RangeErrorConstructor(`There can only be 1 -${type}- extension`);
				const extension = {
					type,
					value: parseOtherExtensionValue(chunks)
				};
				otherExtensionMap[extension.type] = extension;
				appendToList(extensions, extension);
		}
	} while (chunks.length);
	return { extensions };
}
function parseUnicodeLocaleId(locale) {
	const chunks = splitSubtags(locale);
	const lang = parseUnicodeLanguageId(chunks);
	if (lang.lang === "root") throw new RangeErrorConstructor("Invalid language tag: root");
	return {
		lang,
		...parseExtensions(chunks)
	};
}
// packages/intl-getcanonicallocales/emitter.ts
function appendSubtag(tag, subtag) {
	if (!subtag) return tag;
	return tag ? tag + "-" + subtag : subtag;
}
function emitUnicodeLanguageId(lang) {
	if (!lang) return "";
	let tag = appendSubtag(appendSubtag(lang.lang, lang.script), lang.region);
	const variants = lang.variants;
	for (let i = 0; variants && i < variants.length; i++) tag = appendSubtag(tag, variants[i]);
	return tag;
}
function appendFields(tag, fields) {
	for (let i = 0; i < fields.length; i++) {
		const field = fields[i];
		tag = appendSubtag(tag, field[0]);
		if (field.length > 1) tag = appendSubtag(tag, field[1]);
	}
	return tag;
}
function emitUnicodeLocaleId({ lang, extensions }) {
	let tag = emitUnicodeLanguageId(lang);
	for (let i = 0; i < extensions.length; i++) {
		const ext = extensions[i];
		tag = appendSubtag(tag, ext.type);
		switch (ext.type) {
			case "u":
				for (let j = 0; j < ext.attributes.length; j++) tag = appendSubtag(tag, ext.attributes[j]);
				tag = appendFields(tag, ext.keywords);
				break;
			case "t":
				tag = appendSubtag(tag, lowerCase(emitUnicodeLanguageId(ext.lang)));
				tag = appendFields(tag, ext.fields);
				break;
			default: tag = appendSubtag(tag, ext.value);
		}
	}
	return tag;
}
// node_modules/.aspect_rules_js/@formatjs_generated+cldr.core@0.0.0/node_modules/@formatjs_generated/cldr.core/likelySubtags.js
// Likely regions relevant to ambiguous territory aliases.
const likelyRegions = {
  "ab": "GE",
  "abh": "TJ",
  "acm": "IQ",
  "aii": "IQ",
  "akk": "IQ",
  "arc-Hatr": "IQ",
  "auz": "UZ",
  "axm": "AM",
  "ayp": "IQ",
  "az": "AZ",
  "az-Arab": "IR",
  "bbl": "GE",
  "bdk": "AZ",
  "be": "BY",
  "bhn": "GE",
  "bjm": "IQ",
  "bs": "BA",
  "cal": "MP",
  "chg": "TM",
  "ckb": "IQ",
  "ckm": "HR",
  "crh": "UA",
  "dlm": "HR",
  "dng": "KG",
  "et": "EE",
  "gag": "MD",
  "got": "UA",
  "hr": "HR",
  "hy": "AM",
  "hyw": "AM",
  "ie": "EE",
  "ist": "HR",
  "jct": "UA",
  "jge": "GE",
  "ji": "UA",
  "ka": "GE",
  "kaa": "UZ",
  "kdr": "LT",
  "kjj": "AZ",
  "kk": "KZ",
  "kk-Arab": "CN",
  "kqd": "IQ",
  "kry": "AZ",
  "ku-Arab": "IQ",
  "ku-Cyrl": "AM",
  "ku-Yezi": "GE",
  "ky": "KG",
  "ky-Arab": "CN",
  "ky-Latn": "TR",
  "liv": "LV",
  "lt": "LT",
  "ltg": "LV",
  "lv": "LV",
  "lzz-Geor": "GE",
  "mh": "MH",
  "mid": "IQ",
  "mk": "MK",
  "oav": "GE",
  "olt": "LT",
  "os": "GE",
  "paq": "TJ",
  "pau": "PW",
  "rmc": "SK",
  "rmi": "AM",
  "rue": "UA",
  "ruo": "HR",
  "sdb": "IQ",
  "sdf": "IQ",
  "sgh": "TJ",
  "sgs": "LT",
  "sk": "SK",
  "sl": "SI",
  "sog": "UZ",
  "sov": "PW",
  "sva": "GE",
  "syr": "IQ",
  "tg": "TJ",
  "tg-Arab": "PK",
  "tk": "TM",
  "tkr": "AZ",
  "tly": "AZ",
  "tox": "PW",
  "tpv": "MP",
  "ttt": "AZ",
  "ug-Cyrl": "KZ",
  "uk": "UA",
  "und-Aghb": "AZ",
  "und-Armn": "AM",
  "und-Chrs": "UZ",
  "und-Geor": "GE",
  "und-Goth": "UA",
  "und-Hatr": "IQ",
  "und-Pcun": "IQ",
  "und-Sogd": "UZ",
  "und-Sogo": "UZ",
  "und-Syrc": "IQ",
  "und-Xsux": "IQ",
  "und-Yezi": "GE",
  "uum": "GE",
  "uz": "UZ",
  "uz-Arab": "AF",
  "vic": "SX",
  "vro": "EE",
  "xag": "AZ",
  "xco": "UZ",
  "xmf": "GE",
  "yah": "TJ",
  "yai": "TJ",
  "yi": "UA"
};
// packages/intl-getcanonicallocales/canonicalizer.ts
const create = Object.create;
const keys = Object.keys;
const hasOwn = Function.prototype.call.bind(Object.prototype.hasOwnProperty);
const upperCase = Function.prototype.call.bind(String.prototype.toUpperCase);
const slice = Function.prototype.call.bind(String.prototype.slice);
const sort = Function.prototype.call.bind(Array.prototype.sort);
const find = Function.prototype.call.bind(Array.prototype.find);
function fromTable(table, key) {
	return table && hasOwn(table, key) ? table[key] : void 0;
}
function canonicalizeAttrs(strs) {
	const seen = create(null);
	for (let i = 0; i < strs.length; i++) seen[lowerCase(strs[i])] = true;
	return sort(keys(seen));
}
function canonicalizeKVs(arr, extension) {
	const seen = create(null);
	const aliases = fromTable(extensionAlias, extension);
	const result = [];
	for (let i = 0; i < arr.length; i++) {
		const field = arr[i];
		const key = lowerCase(field[0]);
		if (seen[key]) continue;
		seen[key] = true;
		const value = field.length === 2 ? lowerCase(field[1]) : "";
		let canonical = fromTable(fromTable(aliases, key), value) || value;
		if (extension === "u" && (key === "rg" || key === "sd")) canonical = fromTable(subdivisionAlias, canonical) || canonical;
		appendToList(result, !canonical || extension === "u" && canonical === "true" ? [key] : [key, canonical]);
	}
	return sort(result, compareKV);
}
function compareKV(t1, t2) {
	return t1[0] < t2[0] ? -1 : t1[0] > t2[0] ? 1 : 0;
}
function compareExtension(e1, e2) {
	if (e1.type === "x") return e2.type === "x" ? 0 : 1;
	if (e2.type === "x") return -1;
	return e1.type < e2.type ? -1 : e1.type > e2.type ? 1 : 0;
}
function replaceVariants(source, removed, replacement) {
	const result = [];
	for (let i = 0; i < source.length; i++) {
		const variant = source[i];
		if (!arrayIncludes(removed, variant)) appendToList(result, variant);
	}
	for (let i = 0; i < replacement.length; i++) {
		const variant = replacement[i];
		if (!arrayIncludes(result, variant)) appendToList(result, variant);
	}
	return result;
}
function compareLanguageAliasRules(a, b) {
	const fields = (id) => [
		+(id.lang !== "und"),
		+!!id.script,
		+!!id.region,
		id.variants.length
	];
	const left = fields(a.type), right = fields(b.type);
	let difference = 0;
	for (let i = 0; i < left.length; i++) difference += right[i] - left[i];
	if (difference) return difference;
	for (let i = 0; i < left.length; i++) if (!!left[i] !== !!right[i]) return right[i] ? 1 : -1;
	const leftTag = emitUnicodeLanguageId(a.type), rightTag = emitUnicodeLanguageId(b.type);
	return leftTag < rightTag ? -1 : leftTag > rightTag ? 1 : 0;
}
const languageAliasRules = Object.keys(languageAlias).reduce((rules, from) => {
	const to = languageAlias[from];
	let type;
	const source = splitSubtags(from);
	try {
		type = parseUnicodeLanguageId(source);
	} catch {
		return rules;
	}
	if (source.length) return rules;
	const target = splitSubtags(to);
	const replacement = parseUnicodeLanguageId(target);
	if (target.length) throw new Error(`Invalid language alias replacement: ${to}`);
	appendToList(rules, {
		type,
		replacement
	});
	return rules;
}, []).sort(compareLanguageAliasRules).reduce((groups, rule) => {
	appendToList(groups[rule.type.lang] ||= [], rule);
	return groups;
}, Object.create(null));
function canonicalizeUnicodeLanguageId(unicodeLanguageId) {
	unicodeLanguageId.lang = lowerCase(unicodeLanguageId.lang);
	if (unicodeLanguageId.script) unicodeLanguageId.script = upperCase(unicodeLanguageId.script[0]) + lowerCase(slice(unicodeLanguageId.script, 1));
	if (unicodeLanguageId.region) unicodeLanguageId.region = upperCase(unicodeLanguageId.region);
	const lowerVariants = [];
	for (let i = 0; i < unicodeLanguageId.variants.length; i++) appendToList(lowerVariants, lowerCase(unicodeLanguageId.variants[i]));
	unicodeLanguageId.variants = lowerVariants;
	const original = emitUnicodeLanguageId(unicodeLanguageId);
	let finalLangAst = unicodeLanguageId;
	const matches = ({ type }) => (!type.script || type.script === finalLangAst.script) && (!type.region || type.region === finalLangAst.region) && arrayEvery(type.variants, (variant) => arrayIncludes(finalLangAst.variants, variant));
	const rules = languageAliasRules[finalLangAst.lang];
	const languageRule = rules && find(rules, matches);
	const undRule = finalLangAst.lang !== "und" && languageAliasRules.und ? find(languageAliasRules.und, matches) : void 0;
	const matched = !languageRule ? undRule : !undRule ? languageRule : compareLanguageAliasRules(languageRule, undRule) <= 0 ? languageRule : undRule;
	if (matched) {
		const { type, replacement } = matched;
		finalLangAst = {
			lang: type.lang !== "und" || finalLangAst.lang === "und" ? replacement.lang : finalLangAst.lang,
			script: type.script ? replacement.script : finalLangAst.script || replacement.script,
			region: type.region ? replacement.region : finalLangAst.region || replacement.region,
			variants: replaceVariants(finalLangAst.variants, type.variants, replacement.variants)
		};
		return canonicalizeUnicodeLanguageId(finalLangAst);
	}
	if (finalLangAst.region) {
		const region = upperCase(finalLangAst.region);
		const regionAlias = fromTable(territoryAlias, region);
		let replacedRegion;
		if (regionAlias) {
			const regions = splitSubtags(regionAlias, " ");
			replacedRegion = regions[0];
			const likelyRegion = fromTable(likelyRegions, emitUnicodeLanguageId({
				lang: finalLangAst.lang,
				script: finalLangAst.script,
				variants: []
			})) || fromTable(likelyRegions, finalLangAst.lang);
			if (likelyRegion) {
				if (arrayIndexOf(regions, likelyRegion) > -1) replacedRegion = likelyRegion;
			}
		}
		if (replacedRegion) finalLangAst.region = replacedRegion;
		finalLangAst.region = upperCase(finalLangAst.region);
	}
	if (finalLangAst.script) {
		finalLangAst.script = upperCase(finalLangAst.script[0]) + lowerCase(slice(finalLangAst.script, 1));
		const alias = fromTable(scriptAlias, finalLangAst.script);
		if (alias) finalLangAst.script = alias;
	}
	if (finalLangAst.variants.length) {
		for (let i = 0; i < finalLangAst.variants.length; i++) {
			const alias = fromTable(variantAlias, lowerCase(finalLangAst.variants[i]));
			if (alias) {
				if (isUnicodeVariantSubtag(alias)) finalLangAst.variants[i] = alias;
				else if (isUnicodeLanguageSubtag(alias)) finalLangAst.lang = alias;
			}
		}
		const variants = sort(finalLangAst.variants);
		let count = 1;
		for (let i = 1; i < variants.length; i++) {
			const variant = variants[i];
			if (variant !== variants[count - 1]) variants[count++] = variant;
		}
		variants.length = count;
	}
	return emitUnicodeLanguageId(finalLangAst) === original ? finalLangAst : canonicalizeUnicodeLanguageId(finalLangAst);
}
/**
* Canonicalize based on
* https://www.unicode.org/reports/tr35/tr35.html#Canonical_Unicode_Locale_Identifiers
* https://tc39.es/ecma402/#sec-canonicalizeunicodelocaleid
* IMPORTANT: This modifies the object inline
* @param locale
*/
function CanonicalizeUnicodeLocaleId(locale) {
	locale.lang = canonicalizeUnicodeLanguageId(locale.lang);
	if (locale.extensions) {
		for (let i = 0; i < locale.extensions.length; i++) {
			const extension = locale.extensions[i];
			switch (extension.type) {
				case "u":
					extension.keywords = canonicalizeKVs(extension.keywords, "u");
					if (extension.attributes) extension.attributes = canonicalizeAttrs(extension.attributes);
					break;
				case "t":
					if (extension.lang) extension.lang = canonicalizeUnicodeLanguageId(extension.lang);
					extension.fields = canonicalizeKVs(extension.fields, "t");
					break;
				default: extension.value = lowerCase(extension.value);
			}
		}
		sort(locale.extensions, compareExtension);
	}
	return locale;
}
// packages/intl-getcanonicallocales/index.ts
function CanonicalizeLocaleList(locales) {
	if (locales === void 0) return [];

	#ifdef JX_INTL_LOCALE
	const single = localeSlots(locales)?.locale;
	if (single !== undefined) return [single];
#endif
	const list = typeof locales === "string" ? [locales] : ToObject(locales);
	const length = +list.length;
	const len = length !== length ? 0 : mathMin(mathMax(mathTrunc(length), 0), 0x1fffffffffffff);
	const seen = [];
	for (let k = 0; k < len; k++) {
		if (!(k in list)) continue;
		const value = list[k];
		if (typeof value !== "string" && !IsObject(value)) throw new TypeErrorConstructor$1("Locale list entries must be strings or objects");
		#ifdef JX_INTL_LOCALE
		const branded = localeSlots(value)?.locale;
		const canonicalizedTag = branded ?? emitUnicodeLocaleId(CanonicalizeUnicodeLocaleId(parseUnicodeLocaleId(ToString(value))));
#else
		const canonicalizedTag = emitUnicodeLocaleId(CanonicalizeUnicodeLocaleId(parseUnicodeLocaleId(ToString(value))));
#endif
		if (arrayIndexOf(seen, canonicalizedTag) < 0) appendToList(seen, canonicalizedTag);
	}
	return seen;
}
const getCanonicalLocales = { getCanonicalLocales(locales) {
	return CanonicalizeLocaleList(locales);
} }.getCanonicalLocales;
#ifdef JX_INTL_LOCALE
function makeLocale() {
#include "locale-object.js"
}
return [makeLocale(), getCanonicalLocales];
})
#else
return getCanonicalLocales;
})()
#endif
