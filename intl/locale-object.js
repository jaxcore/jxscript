/* Adapted from @formatjs/intl-locale 5.5.3, MIT license (see canonical-locales.js).
 * CLDR locale data: see LICENSE-UNICODE.txt. */
// packages/ecma262-abstract/intrinsics.js
const numberFrom = Number;
const objectFrom = Object;
const objectCreate = Object.create;

Number.isInteger;
Number.isFinite;
Number.isSafeInteger;
const ErrorConstructor = Error;
const TypeErrorConstructor$1 = TypeError;
const RangeErrorConstructor = RangeError;
const arrayApply = Reflect.apply;
Array.prototype.every;
const some = Array.prototype.some;
function arraySome(values, predicate) {
	return arrayApply(some, values, [predicate]);
}
Array.prototype.includes;
const indexOf$1 = Array.prototype.indexOf;
function arrayIndexOf(values, search) {
	return arrayApply(indexOf$1, values, [search]);
}
const defineProperty$2 = Object.defineProperty;
function setDataProperty(target, key, value) {
	defineProperty$2(target, key, {
		__proto__: null,
		value,
		writable: true,
		enumerable: true,
		configurable: true
	});
}

function getInternalSlots(value) {
	const slots = localeSlots(value);
	if (!slots) throw new TypeError("Expected an Intl.Locale object");
	return slots;
}
const supportedValuesOf = Intl.supportedValuesOf;
// packages/ecma262-abstract/IsObject.js
function IsObject(value) {
	return value !== null && (typeof value === "object" || typeof value === "function" || typeof value === "undefined" && value !== void 0);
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
// packages/ecma402-abstract/IsUnicodeLocaleIdentifierType.js
const typeApply = Reflect.apply;
const charCodeAt = String.prototype.charCodeAt;
/** Tests the Unicode locale identifier `type` grammar, not locale support. */
function IsUnicodeLocaleIdentifierType(value) {
	let length = 0;
	for (let index = 0; index < value.length; index++) {
		const code = typeApply(charCodeAt, value, [index]);
		if (code === 45) {
			if (length < 3) return false;
			length = 0;
			continue;
		}
		const letter = code | 32;
		if (!(letter >= 97 && letter <= 122) && !(code >= 48 && code <= 57)) return false;
		if (++length > 8) return false;
	}
	return length >= 3;
}
// packages/ecma262-abstract/HasOwnProperty.js
const hasOwn = Function.prototype.call.bind(Object.prototype.hasOwnProperty);
function HasOwnProperty(o, prop) {
	return hasOwn(o, prop);
}
// packages/ecma262-abstract/SameValue.js
function SameValue(x, y) {
	if (x === y) return x !== 0 || 1 / x === 1 / y;
	return x !== x && y !== y;
}
// packages/ecma262-abstract/ToObject.js
/**
* https://tc39.es/ecma262/#sec-toobject
*/
function ToObject(arg) {
	if (arg === void 0 || arg === null) throw new TypeErrorConstructor$1("undefined/null cannot be converted to object");
	return objectFrom(arg);
}
// packages/ecma402-abstract/CoerceOptionsToObject.js
const createObject$1 = Object.create;
/**
* https://tc39.es/ecma402/#sec-coerceoptionstoobject
* @param options
* @returns
*/
function CoerceOptionsToObject(options) {
	if (options === void 0) return createObject$1(null);
	return ToObject(options);
}
// packages/ecma402-abstract/GetOption.js
const optionApply = Reflect.apply;
const optionJoin = Array.prototype.join;
/**
* https://tc39.es/ecma402/#sec-getoption
* @param opts
* @param prop
* @param type
* @param values
* @param fallback
*/
function GetOption(opts, prop, type, values, fallback) {
	if (!IsObject(opts)) throw new TypeErrorConstructor$1("Options must be an object");
	let value = opts[prop];
	if (value !== void 0) {
		if (type !== "boolean" && type !== "string") throw new TypeErrorConstructor$1("invalid type");
		if (type === "boolean") value = !!value;
		if (type === "string") value = ToString(value);
		if (values?.length && !arraySome(values, (val) => val === value)) throw new RangeErrorConstructor(`${value} is not within ${optionApply(optionJoin, values, [", "])}`);
		return value;
	}
	return fallback;
}
function invariant(condition, message, Err = ErrorConstructor) {
	if (!condition) throw new Err(message);
}
function scriptDirections(key) {
	if (" Adlm Arab Armi Avst Chrs Cprt Elym Gara Hatr Hebr Hung Khar Lydi Mand Mani Mend Merc Mero Narb Nbat Nkoo Orkh Ougr Palm Phli Phlp Phnx Prti Rohg Samr Sarb Sidt Sogd Sogo Syrc Thaa Yezi ".includes(" " + key + " ")) return "rtl";
	if (" Aghb Ahom Armn Bali Bamu Bass Batk Beng Berf Bhks Bopo Brah Bugi Buhd Cakm Cans Cari Cham Cher Copt Cpmn Cyrl Deva Diak Dogr Dsrt Dupl Egyp Elba Ethi Geor Glag Gong Gonm Goth Gran Grek Gujr Gukh Guru Hanb Hang Hani Hano Hans Hant Hira Hluw Hmng Hmnp Ital Jamo Java Jpan Jurc Kali Kana Kawi Khmr Khoj Kits Knda Kore Krai Kthi Lana Laoo Latn Lepc Limb Lina Linb Lisu Lyci Mahj Maka Marc Medf Mlym Modi Mong Mroo Mtei Mult Mymr Nagm Nand Newa Nshu Ogam Olck Onao Orya Osge Osma Pauc Pcun Perm Phag Plrd Rjng Runr Saur Seal Sgnw Shaw Shrd Sidd Sind Sinh Sora Soyo Sund Sunu Sylo Tagb Takr Tale Talu Taml Tang Tavt Tayo Telu Tfng Tglg Thai Tibt Tirh Tnsa Todr Tols Toto Tutg Ugar Vaii Vith Wara Wcho Xpeo Xsux Yiii Zanb ".includes(" " + key + " ")) return "ltr";
}
// node_modules/.aspect_rules_js/@formatjs_generated+cldr.locale@0.0.0/node_modules/@formatjs_generated/cldr.locale/timezones.js
const timezones = {
	"ad": ["Europe/Andorra"],
	"ae": ["Asia/Dubai"],
	"af": ["Asia/Kabul"],
	"ag": ["America/Antigua"],
	"ai": ["America/Anguilla"],
	"al": ["Europe/Tirane"],
	"am": ["Asia/Yerevan"],
	"an": ["America/Curacao"],
	"ao": ["Africa/Luanda"],
	"aq": [
		"Antarctica/McMurdo",
		"Antarctica/Casey",
		"Antarctica/Davis",
		"Antarctica/DumontDUrville",
		"Antarctica/Mawson",
		"Antarctica/McMurdo",
		"Antarctica/Palmer",
		"Antarctica/Rothera",
		"Antarctica/Syowa",
		"Antarctica/Troll",
		"Antarctica/Vostok"
	],
	"ar": [
		"America/Buenos_Aires",
		"America/Cordoba",
		"America/Catamarca",
		"America/Argentina/La_Rioja",
		"America/Jujuy",
		"America/Argentina/San_Luis",
		"America/Mendoza",
		"America/Argentina/Rio_Gallegos",
		"America/Argentina/Salta",
		"America/Argentina/Tucuman",
		"America/Argentina/San_Juan",
		"America/Argentina/Ushuaia"
	],
	"as": ["Pacific/Pago_Pago"],
	"at": ["Europe/Vienna"],
	"au": [
		"Australia/Adelaide",
		"Australia/Broken_Hill",
		"Australia/Brisbane",
		"Australia/Darwin",
		"Australia/Eucla",
		"Australia/Hobart",
		"Australia/Hobart",
		"Australia/Lindeman",
		"Australia/Lord_Howe",
		"Australia/Melbourne",
		"Antarctica/Macquarie",
		"Australia/Perth",
		"Australia/Sydney"
	],
	"aw": ["America/Aruba"],
	"az": ["Asia/Baku"],
	"ba": ["Europe/Sarajevo"],
	"bb": ["America/Barbados"],
	"bd": ["Asia/Dhaka"],
	"be": ["Europe/Brussels"],
	"bf": ["Africa/Ouagadougou"],
	"bg": ["Europe/Sofia"],
	"bh": ["Asia/Bahrain"],
	"bi": ["Africa/Bujumbura"],
	"bj": ["Africa/Porto-Novo"],
	"bm": ["Atlantic/Bermuda"],
	"bn": ["Asia/Brunei"],
	"bo": ["America/La_Paz"],
	"bq": ["America/Kralendijk"],
	"br": [
		"America/Araguaina",
		"America/Belem",
		"America/Boa_Vista",
		"America/Cuiaba",
		"America/Campo_Grande",
		"America/Eirunepe",
		"America/Noronha",
		"America/Fortaleza",
		"America/Manaus",
		"America/Maceio",
		"America/Porto_Velho",
		"America/Rio_Branco",
		"America/Recife",
		"America/Sao_Paulo",
		"America/Bahia",
		"America/Santarem"
	],
	"bs": ["America/Nassau"],
	"bt": ["Asia/Thimphu"],
	"bw": ["Africa/Gaborone"],
	"by": ["Europe/Minsk"],
	"bz": ["America/Belize"],
	"ca": [
		"America/Creston",
		"America/Edmonton",
		"America/Winnipeg",
		"America/Fort_Nelson",
		"America/Glace_Bay",
		"America/Goose_Bay",
		"America/Halifax",
		"America/Iqaluit",
		"America/Moncton",
		"America/Toronto",
		"America/Toronto",
		"America/Iqaluit",
		"America/Resolute",
		"America/Regina",
		"America/St_Johns",
		"America/Toronto",
		"America/Toronto",
		"America/Vancouver",
		"America/Winnipeg",
		"America/Blanc-Sablon",
		"America/Cambridge_Bay",
		"America/Dawson",
		"America/Dawson_Creek",
		"America/Rankin_Inlet",
		"America/Inuvik",
		"America/Whitehorse",
		"America/Swift_Current",
		"America/Edmonton",
		"America/Coral_Harbour"
	],
	"cc": ["Indian/Cocos"],
	"cd": ["Africa/Lubumbashi", "Africa/Kinshasa"],
	"cf": ["Africa/Bangui"],
	"cg": ["Africa/Brazzaville"],
	"ch": ["Europe/Zurich"],
	"ci": ["Africa/Abidjan"],
	"ck": ["Pacific/Rarotonga"],
	"cl": [
		"America/Coyhaique",
		"Pacific/Easter",
		"America/Punta_Arenas",
		"America/Santiago"
	],
	"cm": ["Africa/Douala"],
	"cn": [
		"Asia/Shanghai",
		"Asia/Shanghai",
		"Asia/Urumqi",
		"Asia/Shanghai",
		"Asia/Urumqi"
	],
	"co": ["America/Bogota"],
	"cr": ["America/Costa_Rica"],
	"cs": ["CST6CDT"],
	"cu": ["America/Havana"],
	"cv": ["Atlantic/Cape_Verde"],
	"cx": ["Indian/Christmas"],
	"cy": ["Asia/Famagusta", "Asia/Nicosia"],
	"cz": ["Europe/Prague"],
	"de": ["Europe/Berlin", "Europe/Busingen"],
	"dj": ["Africa/Djibouti"],
	"dk": ["Europe/Copenhagen"],
	"dm": ["America/Dominica"],
	"do": ["America/Santo_Domingo"],
	"dz": ["Africa/Algiers"],
	"ec": ["Pacific/Galapagos", "America/Guayaquil"],
	"ee": ["Europe/Tallinn"],
	"eg": ["Africa/Cairo"],
	"eh": ["Africa/El_Aaiun"],
	"er": ["Africa/Asmera"],
	"es": [
		"Africa/Ceuta",
		"Atlantic/Canary",
		"Europe/Madrid",
		"EST5EDT"
	],
	"et": ["Africa/Addis_Ababa"],
	"fi": ["Europe/Helsinki", "Europe/Mariehamn"],
	"fj": ["Pacific/Fiji"],
	"fk": ["Atlantic/Stanley"],
	"fm": [
		"Pacific/Kosrae",
		"Pacific/Ponape",
		"Pacific/Truk"
	],
	"fo": ["Atlantic/Faeroe"],
	"fr": ["Europe/Paris"],
	"ga": [
		"Africa/Libreville",
		"Asia/Gaza",
		"Asia/Gaza"
	],
	"gb": ["Europe/London"],
	"gd": ["America/Grenada"],
	"ge": ["Asia/Tbilisi"],
	"gf": ["America/Cayenne"],
	"gg": ["Europe/Guernsey"],
	"gh": ["Africa/Accra"],
	"gi": ["Europe/Gibraltar"],
	"gl": [
		"America/Danmarkshavn",
		"America/Godthab",
		"America/Scoresbysund",
		"America/Thule"
	],
	"gm": ["Africa/Banjul", "Etc/GMT"],
	"gn": ["Africa/Conakry"],
	"gp": [
		"America/Guadeloupe",
		"America/Marigot",
		"America/St_Barthelemy"
	],
	"gq": ["Africa/Malabo"],
	"gr": ["Europe/Athens"],
	"gs": ["Atlantic/South_Georgia"],
	"gt": ["America/Guatemala"],
	"gu": ["Pacific/Guam"],
	"gw": ["Africa/Bissau"],
	"gy": ["America/Guyana"],
	"he": ["Asia/Hebron"],
	"hk": ["Asia/Hong_Kong"],
	"hn": ["America/Tegucigalpa"],
	"hr": ["Europe/Zagreb"],
	"ht": ["America/Port-au-Prince"],
	"hu": ["Europe/Budapest"],
	"id": [
		"Asia/Jayapura",
		"Asia/Jakarta",
		"Asia/Makassar",
		"Asia/Pontianak"
	],
	"ie": ["Europe/Dublin"],
	"im": ["Europe/Isle_of_Man"],
	"in": ["Asia/Calcutta"],
	"io": ["Indian/Chagos"],
	"iq": ["Asia/Baghdad"],
	"ir": ["Asia/Tehran"],
	"is": ["Atlantic/Reykjavik"],
	"it": ["Europe/Rome"],
	"je": ["Asia/Jerusalem", "Europe/Jersey"],
	"jm": ["America/Jamaica"],
	"jo": ["Asia/Amman"],
	"jp": ["Asia/Tokyo"],
	"ke": ["Africa/Nairobi"],
	"kg": ["Asia/Bishkek"],
	"kh": ["Asia/Phnom_Penh"],
	"ki": [
		"Pacific/Kiritimati",
		"Pacific/Enderbury",
		"Pacific/Tarawa"
	],
	"km": ["Indian/Comoro"],
	"kn": ["America/St_Kitts"],
	"kp": ["Asia/Pyongyang"],
	"kr": ["Asia/Seoul"],
	"kw": ["Asia/Kuwait"],
	"ky": ["America/Cayman"],
	"kz": [
		"Asia/Aqtau",
		"Asia/Aqtobe",
		"Asia/Almaty",
		"Asia/Atyrau",
		"Asia/Qostanay",
		"Asia/Qyzylorda",
		"Asia/Oral"
	],
	"la": ["Asia/Vientiane"],
	"lb": ["Asia/Beirut"],
	"lc": ["America/St_Lucia"],
	"li": ["Europe/Vaduz"],
	"lk": ["Asia/Colombo"],
	"lr": ["Africa/Monrovia"],
	"ls": ["Africa/Maseru"],
	"lt": ["Europe/Vilnius"],
	"lu": ["Europe/Luxembourg"],
	"lv": ["Europe/Riga"],
	"ly": ["Africa/Tripoli"],
	"ma": ["Africa/Casablanca"],
	"mc": ["Europe/Monaco"],
	"md": ["Europe/Chisinau"],
	"me": ["Europe/Podgorica"],
	"mg": ["Indian/Antananarivo"],
	"mh": ["Pacific/Kwajalein", "Pacific/Majuro"],
	"mk": ["Europe/Skopje"],
	"ml": ["Africa/Bamako"],
	"mm": ["Asia/Rangoon"],
	"mn": [
		"Asia/Ulaanbaatar",
		"Asia/Hovd",
		"Asia/Ulaanbaatar"
	],
	"mo": ["Asia/Macau"],
	"mp": ["Pacific/Saipan"],
	"mq": ["America/Martinique"],
	"mr": ["Africa/Nouakchott"],
	"ms": ["America/Montserrat", "MST7MDT"],
	"mt": ["Europe/Malta"],
	"mu": ["Indian/Mauritius"],
	"mv": ["Indian/Maldives"],
	"mw": ["Africa/Blantyre"],
	"mx": [
		"America/Chihuahua",
		"America/Ciudad_Juarez",
		"America/Cancun",
		"America/Hermosillo",
		"America/Matamoros",
		"America/Mexico_City",
		"America/Merida",
		"America/Monterrey",
		"America/Mazatlan",
		"America/Ojinaga",
		"America/Bahia_Banderas",
		"America/Tijuana",
		"America/Tijuana"
	],
	"my": ["Asia/Kuching", "Asia/Kuala_Lumpur"],
	"mz": ["Africa/Maputo"],
	"na": ["Africa/Windhoek"],
	"nc": ["Pacific/Noumea"],
	"ne": ["Africa/Niamey"],
	"nf": ["Pacific/Norfolk"],
	"ng": ["Africa/Lagos"],
	"ni": ["America/Managua"],
	"nl": ["Europe/Amsterdam"],
	"no": ["Europe/Oslo"],
	"np": ["Asia/Katmandu"],
	"nr": ["Pacific/Nauru"],
	"nu": ["Pacific/Niue"],
	"nz": ["Pacific/Auckland", "Pacific/Chatham"],
	"om": ["Asia/Muscat"],
	"pa": ["America/Panama"],
	"pe": ["America/Lima"],
	"pf": [
		"Pacific/Gambier",
		"Pacific/Marquesas",
		"Pacific/Tahiti"
	],
	"pg": ["Pacific/Port_Moresby", "Pacific/Bougainville"],
	"ph": ["Asia/Manila"],
	"pk": ["Asia/Karachi"],
	"pl": ["Europe/Warsaw"],
	"pm": ["America/Miquelon"],
	"pn": ["Pacific/Pitcairn"],
	"pr": ["America/Puerto_Rico"],
	"ps": ["PST8PDT"],
	"pt": [
		"Atlantic/Madeira",
		"Europe/Lisbon",
		"Atlantic/Azores"
	],
	"pw": ["Pacific/Palau"],
	"py": ["America/Asuncion"],
	"qa": ["Asia/Qatar"],
	"re": ["Indian/Reunion"],
	"ro": ["Europe/Bucharest"],
	"rs": ["Europe/Belgrade"],
	"ru": [
		"Europe/Astrakhan",
		"Asia/Barnaul",
		"Asia/Chita",
		"Asia/Anadyr",
		"Asia/Magadan",
		"Asia/Irkutsk",
		"Europe/Kaliningrad",
		"Asia/Khandyga",
		"Asia/Krasnoyarsk",
		"Europe/Samara",
		"Europe/Kirov",
		"Europe/Moscow",
		"Asia/Novokuznetsk",
		"Asia/Omsk",
		"Asia/Novosibirsk",
		"Asia/Kamchatka",
		"Europe/Saratov",
		"Asia/Srednekolymsk",
		"Asia/Tomsk",
		"Europe/Ulyanovsk",
		"Asia/Ust-Nera",
		"Asia/Sakhalin",
		"Europe/Volgograd",
		"Asia/Vladivostok",
		"Asia/Yekaterinburg",
		"Asia/Yakutsk"
	],
	"rw": ["Africa/Kigali"],
	"sa": ["Asia/Riyadh"],
	"sb": ["Pacific/Guadalcanal"],
	"sc": ["Indian/Mahe"],
	"sd": ["Africa/Khartoum"],
	"se": ["Europe/Stockholm"],
	"sg": ["Asia/Singapore"],
	"sh": ["Atlantic/St_Helena"],
	"si": ["Europe/Ljubljana"],
	"sj": ["Arctic/Longyearbyen"],
	"sk": ["Europe/Bratislava"],
	"sl": ["Africa/Freetown"],
	"sm": ["Europe/San_Marino"],
	"sn": ["Africa/Dakar"],
	"so": ["Africa/Mogadishu"],
	"sr": ["America/Paramaribo"],
	"ss": ["Africa/Juba"],
	"st": ["Africa/Sao_Tome"],
	"sv": ["America/El_Salvador"],
	"sx": ["America/Lower_Princes"],
	"sy": ["Asia/Damascus"],
	"sz": ["Africa/Mbabane"],
	"tc": ["America/Grand_Turk"],
	"td": ["Africa/Ndjamena"],
	"tf": ["Indian/Kerguelen"],
	"tg": ["Africa/Lome"],
	"th": ["Asia/Bangkok"],
	"tj": ["Asia/Dushanbe"],
	"tk": ["Pacific/Fakaofo"],
	"tl": ["Asia/Dili"],
	"tm": ["Asia/Ashgabat"],
	"tn": ["Africa/Tunis"],
	"to": ["Pacific/Tongatapu"],
	"tr": ["Europe/Istanbul"],
	"tt": ["America/Port_of_Spain"],
	"tv": ["Pacific/Funafuti"],
	"tw": ["Asia/Taipei"],
	"tz": ["Africa/Dar_es_Salaam"],
	"ua": [
		"Europe/Kiev",
		"Europe/Kiev",
		"Europe/Simferopol",
		"Europe/Kiev"
	],
	"ug": ["Africa/Kampala"],
	"um": [
		"Pacific/Wake",
		"Pacific/Honolulu",
		"Pacific/Midway"
	],
	"un": ["Etc/Unknown"],
	"us": [
		"America/Adak",
		"America/Indiana/Marengo",
		"America/Anchorage",
		"America/Boise",
		"America/Chicago",
		"America/Denver",
		"America/Detroit",
		"Pacific/Honolulu",
		"America/Indianapolis",
		"America/Indiana/Vevay",
		"America/Juneau",
		"America/Indiana/Knox",
		"America/Los_Angeles",
		"America/Louisville",
		"America/Menominee",
		"America/Kentucky/Monticello",
		"America/Metlakatla",
		"America/Denver",
		"America/North_Dakota/Center",
		"America/North_Dakota/New_Salem",
		"America/New_York",
		"America/Indiana/Vincennes",
		"America/Nome",
		"America/Phoenix",
		"America/Sitka",
		"America/Indiana/Tell_City",
		"America/Indiana/Winamac",
		"America/Indiana/Petersburg",
		"America/North_Dakota/Beulah",
		"America/Yakutat"
	],
	"ut": [
		"Etc/UTC",
		"Etc/GMT-1",
		"Etc/GMT-2",
		"Etc/GMT-3",
		"Etc/GMT-4",
		"Etc/GMT-5",
		"Etc/GMT-6",
		"Etc/GMT-7",
		"Etc/GMT-8",
		"Etc/GMT-9",
		"Etc/GMT-10",
		"Etc/GMT-11",
		"Etc/GMT-12",
		"Etc/GMT-13",
		"Etc/GMT-14",
		"Etc/GMT+1",
		"Etc/GMT+2",
		"Etc/GMT+3",
		"Etc/GMT+4",
		"Etc/GMT+5",
		"Etc/GMT+6",
		"Etc/GMT+7",
		"Etc/GMT+8",
		"Etc/GMT+9",
		"Etc/GMT+10",
		"Etc/GMT+11",
		"Etc/GMT+12"
	],
	"uy": ["America/Montevideo"],
	"uz": ["Asia/Samarkand", "Asia/Tashkent"],
	"va": ["Europe/Vatican"],
	"vc": ["America/St_Vincent"],
	"ve": ["America/Caracas"],
	"vg": ["America/Tortola"],
	"vi": ["America/St_Thomas"],
	"vn": ["Asia/Saigon"],
	"vu": ["Pacific/Efate"],
	"wf": ["Pacific/Wallis"],
	"ws": ["Pacific/Apia"],
	"ye": ["Asia/Aden"],
	"yt": ["Indian/Mayotte"],
	"za": ["Africa/Johannesburg"],
	"zm": ["Africa/Lusaka"],
	"zw": ["Africa/Harare"]
};
// node_modules/.aspect_rules_js/@formatjs_generated+cldr.locale@0.0.0/node_modules/@formatjs_generated/cldr.locale/hour-cycles.js
function hourCycles(key) {
	if (" 001 AC AF AI AR AZ BA BG BI BW BY BZ CC CF CH CK CL CM CN CX DG EA ES FK FO GB GE GG GI GL GQ GS HU IC IE IM IO JE KE KG KM LA LI LK LT LU LV MA ME MG MK MM MN MS MT MU MV NF NG NO NP NR NU PF PL PN PY RS RW SC SH SM SN SX TA TF TH TJ TL TM TZ UA UG UY UZ VA VN XK ZA ZW af-ZA ca-ES en-IL es-BR es-ES es-GQ fr-CA gl-ES it-CH it-IT zu-ZA ".includes(" " + key + " ")) return ["h23", "h12"];
	if (" 419 AE AG AL AS AU BB BD BH BM BN BO BS BT CA CO CR CU CY DJ DM DO DZ EC EG EH ER ET FJ FM GD GH GM GR GT GU GY HK HN IN IQ JM JO KH KI KN KP KR KW KY LB LC LR LS LY MH MO MP MR MW MX MY NA NI NZ OM PA PE PG PH PK PR PS PW QA SA SB SD SG SL SO SS SV SY SZ TC TD TN TO TT TW UM US VC VE VG VI VU WS YE ar-001 en-001 en-HK en-MY gu-IN hi-IN kn-IN ml-IN mr-IN pa-IN ta-IN te-IN ".includes(" " + key + " ")) return ["h12", "h23"];
	if (" AD AM AO AT AW AX BE BF BJ BL BQ BR CD CG CI CP CV CW CZ DE DK EE FI FR GA GF GN GP GW HR HT ID IL IR IS IT KZ MC MD MF ML MQ MZ NC NE NL PM PT RE RO RU SE SI SJ SK SR ST TG TR WF YT ZM ku-SY ".includes(" " + key + " ")) return ["h23"];
	if (" JP ".includes(" " + key + " ")) return ["h23", "h11", "h12"];
}
// node_modules/.aspect_rules_js/@formatjs_generated+cldr.locale@0.0.0/node_modules/@formatjs_generated/cldr.locale/calendars.js
function calendars(key) {
	if (" 001 ".includes(" " + key + " ")) return ["gregorian"];
	if (" AE BH KW QA ".includes(" " + key + " ")) return ["gregorian", "islamic-umalqura", "islamic", "islamic-civil", "islamic-tbla"];
	if (" AF IR ".includes(" " + key + " ")) return ["persian", "gregorian", "islamic", "islamic-civil", "islamic-tbla"];
	if (" AL AZ MV TJ TM TR UZ XK ".includes(" " + key + " ")) return ["gregorian", "islamic-civil", "islamic-tbla"];
	if (" BD DJ DZ EH ER ID IQ JO KM LB LY MA MR MY NE OM PK PS SD SY TD TN YE ".includes(" " + key + " ")) return ["gregorian", "islamic", "islamic-civil", "islamic-tbla"];
	if (" CN CX HK MO SG ".includes(" " + key + " ")) return ["gregorian", "chinese"];
	if (" EG ".includes(" " + key + " ")) return ["gregorian", "coptic", "islamic", "islamic-civil", "islamic-tbla"];
	if (" ET ".includes(" " + key + " ")) return ["gregorian", "ethiopic"];
	if (" IL ".includes(" " + key + " ")) return ["gregorian", "hebrew", "islamic", "islamic-civil", "islamic-tbla"];
	if (" IN ".includes(" " + key + " ")) return ["gregorian", "indian"];
	if (" JP ".includes(" " + key + " ")) return ["gregorian", "japanese"];
	if (" KR ".includes(" " + key + " ")) return ["gregorian", "dangi"];
	if (" SA ".includes(" " + key + " ")) return ["gregorian", "islamic-umalqura", "islamic", "islamic-rgsa"];
	if (" TH ".includes(" " + key + " ")) return ["buddhist", "gregorian"];
	if (" TW ".includes(" " + key + " ")) return ["gregorian", "roc", "chinese"];
}
// node_modules/.aspect_rules_js/@formatjs_generated+cldr.locale@0.0.0/node_modules/@formatjs_generated/cldr.locale/week-data.js
function weekData(key) {
	if (" 001 AC AE AI AL AM AO AQ AR AU AW AZ BA BB BF BI BJ BL BM BN BO BQ BV BY CC CD CF CG CI CK CL CM CN CP CQ CR CU CV CW CX CY DG EA EC EH ER FK FM GA GD GE GH GL GM GN GQ GS GW GY HM HR HT IC IO KG KI KM KN KP KY KZ LB LC LK LR LS LV MA MD ME MF MG MK ML MN MP MR MS MU MW MY NA NC NE NF NG NR NU NZ PF PG PM PN PS PW RO RS RW SB SC SH SI SL SN SO SR SS ST SX SZ TA TC TD TF TG TJ TK TL TM TN TO TR TV TZ UA UY UZ VC VG VN VU WF XK YT ZM ZZ ".includes(" " + key + " ")) return {"firstDay": 1, "minimalDays": 1, "weekend": [6, 7]};
	if (" AD AT AX BE BG CH CZ DE DK EE ES FI FJ FO FR GB GF GG GI GP GR HU IE IM IT JE LI LT LU MC MQ NL NO PL RE RU SE SJ SK SM VA ".includes(" " + key + " ")) return {"firstDay": 1, "minimalDays": 4, "weekend": [6, 7]};
	if (" AF ".includes(" " + key + " ")) return {"firstDay": 6, "minimalDays": 1, "weekend": [4, 5]};
	if (" AG AS BD BR BS BT BW BZ CA CO DM DO ET GT GU HK HN ID JM JP KE KH KR LA MH MM MO MT MX MZ NI NP PA PE PH PK PR PY SG SV TH TT TW UM US VE VI WS ZA ZW ".includes(" " + key + " ")) return {"firstDay": 7, "minimalDays": 1, "weekend": [6, 7]};
	if (" BH DZ EG IQ JO KW LY OM QA SD SY ".includes(" " + key + " ")) return {"firstDay": 6, "minimalDays": 1, "weekend": [5, 6]};
	if (" DJ ".includes(" " + key + " ")) return {"firstDay": 6, "minimalDays": 1, "weekend": [6, 7]};
	if (" IL SA YE ".includes(" " + key + " ")) return {"firstDay": 7, "minimalDays": 1, "weekend": [5, 6]};
	if (" IN ".includes(" " + key + " ")) return {"firstDay": 7, "minimalDays": 1, "weekend": [7]};
	if (" IR ".includes(" " + key + " ")) return {"firstDay": 6, "minimalDays": 1, "weekend": [5]};
	if (" IS PT ".includes(" " + key + " ")) return {"firstDay": 7, "minimalDays": 4, "weekend": [6, 7]};
	if (" MV ".includes(" " + key + " ")) return {"firstDay": 5, "minimalDays": 1, "weekend": [6, 7]};
	if (" UG ".includes(" " + key + " ")) return {"firstDay": 1, "minimalDays": 1, "weekend": [7]};
}
// packages/intl-locale/preference-data.ts
const apply$1 = Reflect.apply;
const upperCase = String.prototype.toUpperCase;
const lowerCase$1 = String.prototype.toLowerCase;
const sort = Array.prototype.sort;
function ownEntry(data, key) {
	return typeof data === "function" ? data(key) : HasOwnProperty(data, key) ? data[key] : void 0;
}
function regionalPreferences(data, language, region, regionOverride) {
	const regions = [regionOverride, region];
	for (let index = 0; index < regions.length; index++) {
		const candidate = regions[index];
		if (!candidate) continue;
		const territory = apply$1(upperCase, candidate, []);
		const local = ownEntry(data, `${language}-${territory}`);
		if (local?.length) return local;
		const regional = ownEntry(data, territory);
		if (regional?.length) return regional;
	}
}
function getCalendarPreferenceDataForRegion(region, regionOverride, language) {
	return regionalPreferences(calendars, language, region, regionOverride) ?? [];
}
function getHourCyclesPreferenceDataForLocaleOrRegion(language, region, regionOverride) {
	const values = regionalPreferences(hourCycles, language, region, regionOverride);
	if (!values) return ["h23"];
	const result = [];
	for (let index = 0; index < values.length; index++) setDataProperty(result, index, values[index]);
	return result;
}
function getTimeZonePreferenceForRegion(region) {
	const values = ownEntry(timezones, apply$1(lowerCase$1, region, []));
	const result = [];
	if (values) for (let index = 0; index < values.length; index++) {
		const zone = values[index];
		if (arrayIndexOf(result, zone) === -1) setDataProperty(result, result.length, zone);
	}
	apply$1(sort, result, []);
	return result;
}
function getWeekDataForRegion(region, regionOverride) {
	const override = apply$1(upperCase, regionOverride ?? "", []);
	const territory = apply$1(upperCase, region ?? "", []);
	return ownEntry(weekData, override) ?? ownEntry(weekData, territory) ?? weekData("001");
}
// packages/intl-locale/index.ts
const apply = Reflect.apply;
const createObject = Object.create;
const descriptor = Object.getOwnPropertyDescriptor;
const getPrototypeOf = Object.getPrototypeOf;
const objectPrototype = Object.prototype;
const lowerCase = String.prototype.toLowerCase;
const split = String.prototype.split;
const slice = String.prototype.slice;
const indexOf = String.prototype.indexOf;
const join = Array.prototype.join;
const RELEVANT_EXTENSION_KEYS = [
	"ca",
	"co",
	"hc",
	"kf",
	"kn",
	"nu",
	"fw"
];
function applyOptionsToTag(tag, options) {
	invariant(typeof tag === "string", "language tag must be a string");
	invariant(isStructurallyValidLanguageTag(tag), "malformed language tag", RangeErrorConstructor);
	tag = getCanonicalLocales(tag)[0];
	const language = GetOption(options, "language", "string", void 0, void 0);
	if (language !== void 0) invariant(isUnicodeLanguageSubtag(language), "Malformed unicode_language_subtag", RangeErrorConstructor);
	const script = GetOption(options, "script", "string", void 0, void 0);
	if (script !== void 0) invariant(isUnicodeScriptSubtag(script), "Malformed unicode_script_subtag", RangeErrorConstructor);
	const region = GetOption(options, "region", "string", void 0, void 0);
	if (region !== void 0) invariant(isUnicodeRegionSubtag(region), "Malformed unicode_region_subtag", RangeErrorConstructor);
	const variants = GetOption(options, "variants", "string", void 0, void 0);
	const languageId = parseUnicodeLanguageId(tag);
	if (variants !== void 0) {
		const subtags = apply(split, variants, ["-"]);
		const seen = { __proto__: null };
		for (let index = 0; index < subtags.length; index++) {
			const original = subtags[index];
			if (!isUnicodeVariantSubtag(original)) throw new RangeErrorConstructor("Malformed unicode_variant_subtag");
			const variant = apply(lowerCase, original, []);
			if (seen[variant]) throw new RangeErrorConstructor("Malformed unicode_variant_subtag");
			seen[variant] = true;
			subtags[index] = variant;
		}
		languageId.variants = subtags;
	}
	if (language !== void 0) languageId.lang = language;
	if (script !== void 0) languageId.script = script;
	if (region !== void 0) languageId.region = region;
	return getCanonicalLocales(emitUnicodeLocaleId({
		...parseUnicodeLocaleId(tag),
		lang: languageId
	}))[0];
}
function findUnicodeExtension(extensions) {
	for (let index = 0; index < extensions.length; index++) {
		const extension = extensions[index];
		if (extension.type === "u") return extension;
	}
}
function applyUnicodeExtensionToTag(tag, options) {
	const ast = parseUnicodeLocaleId(tag);
	const extension = findUnicodeExtension(ast.extensions);
	const keywords = extension?.keywords ?? [];
	for (let index = 0; index < RELEVANT_EXTENSION_KEYS.length; index++) {
		const key = RELEVANT_EXTENSION_KEYS[index];
		const value = options[key];
		if (value === void 0) continue;
		let position = 0;
		while (position < keywords.length && keywords[position][0] !== key) position++;
		if (position < keywords.length) keywords[position][1] = value;
		else setDataProperty(keywords, position, [key, value]);
	}
	if (!extension && keywords.length) {
		const extensions = [{
			type: "u",
			keywords,
			attributes: []
		}];
		for (let index = 0; index < ast.extensions.length; index++) setDataProperty(extensions, index + 1, ast.extensions[index]);
		ast.extensions = extensions;
	}
	const result = createObject(null);
	result.locale = getCanonicalLocales(emitUnicodeLocaleId(ast))[0];
	const canonical = findUnicodeExtension(parseUnicodeLocaleId(result.locale).extensions)?.keywords;
	for (let index = 0; canonical && index < canonical.length; index++) {
		const keyword = canonical[index];
		if (HasOwnProperty(options, keyword[0])) result[keyword[0]] = keyword[1];
	}
	return result;
}
function mergeUnicodeLanguageId(lang, script, region, variants = [], replacement) {
	if (!replacement) return {
		lang: lang || "und",
		script,
		region,
		variants
	};
	return {
		lang: !lang || lang === "und" ? replacement.lang : lang,
		script: script || replacement.script,
		region: region || replacement.region,
		variants
	};
}
function addLikelySubtags(tag) {
	const ast = parseUnicodeLocaleId(tag);
	const { lang, variants } = ast.lang;
	const script = ast.lang.script === "Zzzz" ? void 0 : ast.lang.script;
	const region = ast.lang.region === "ZZ" ? void 0 : ast.lang.region;
	if (lang !== "und" && script && region) return tag;
	const candidates = [
		{
			lang,
			script,
			region,
			variants: []
		},
		{
			lang,
			script,
			variants: []
		},
		{
			lang,
			region,
			variants: []
		},
		{
			lang,
			variants: []
		}
	];
	for (let index = 0; index < candidates.length; index++) {
		const key = emitUnicodeLanguageId(candidates[index]);
		const replacement = likelySubtag(key);
		if (!replacement) continue;
		const match = replacement[0] === "-" ? lang + replacement : replacement;
		ast.lang = mergeUnicodeLanguageId(lang, script, region, variants, parseUnicodeLanguageId(match));
		return emitUnicodeLocaleId(ast);
	}
	return tag;
}
/**
* From: https://github.com/unicode-org/icu/blob/4231ca5be053a22a1be24eb891817458c97db709/icu4j/main/classes/core/src/com/ibm/icu/util/ULocale.java#L2395
* @param tag
*/
function removeLikelySubtags(tag) {
	let maxLocale = addLikelySubtags(tag);
	if (!maxLocale) return tag;
	const ast = parseUnicodeLocaleId(maxLocale);
	maxLocale = emitUnicodeLanguageId({
		...parseUnicodeLanguageId(maxLocale),
		variants: []
	});
	const { lang: { lang, script, region, variants } } = ast;
	if (addLikelySubtags(emitUnicodeLanguageId({
		lang,
		variants: []
	})) === maxLocale) return emitUnicodeLocaleId({
		...ast,
		lang: mergeUnicodeLanguageId(lang, void 0, void 0, variants)
	});
	if (region) {
		if (addLikelySubtags(emitUnicodeLanguageId({
			lang,
			region,
			variants: []
		})) === maxLocale) return emitUnicodeLocaleId({
			...ast,
			lang: mergeUnicodeLanguageId(lang, void 0, region, variants)
		});
	}
	if (script) {
		if (addLikelySubtags(emitUnicodeLanguageId({
			lang,
			script,
			variants: []
		})) === maxLocale) return emitUnicodeLocaleId({
			...ast,
			lang: mergeUnicodeLanguageId(lang, script, void 0, variants)
		});
	}
	return emitUnicodeLocaleId(ast);
}
function calendarsOfLocale(loc) {
	const { calendar, locale } = getInternalSlots(loc);
	if (calendar !== void 0) return [calendar];
	const { region, regionOverride } = regionPreference(loc);
	const preferred = getCalendarPreferenceDataForRegion(region, regionOverride, parseUnicodeLanguageId(locale).lang);
	const available = supportedValuesOf("calendar");
	const result = [];
	for (let index = 0; index < preferred.length; index++) {
		const value = preferred[index] === "gregorian" ? "gregory" : preferred[index];
		const tag = getCanonicalLocales(`und-u-ca-${value}`)[0];
		const canonical = parseUnicodeLocaleId(tag).extensions[0].keywords[0][1];
		if (arrayIndexOf(available, canonical) !== -1 && arrayIndexOf(result, canonical) === -1) setDataProperty(result, result.length, canonical);
	}
	return result.length ? result : ["gregory"];
}
let formatterIntl = globalThis.Intl;
function ownDataProperty(object, key) {
	const property = descriptor(object, key);
	return property && descriptor(property, "value");
}
function formatterMethod(owner, name) {
	while (owner !== null && (typeof owner === "object" || typeof owner === "function") && owner !== objectPrototype) {
		const method = ownDataProperty(owner, name)?.value;
		if (typeof method === "function") return method;
		owner = getPrototypeOf(owner);
	}
}
function retainFormatter(name) {
	const providers = /* @__PURE__ */ new WeakMap();
	const get = providers.get.bind(providers);
	const set = providers.set.bind(providers);
	let current;
	const read = () => {
		try {
			formatterIntl ??= ownDataProperty(globalThis, "Intl")?.value;
			const property = formatterIntl && ownDataProperty(formatterIntl, name);
			if (!property) return current;
			const candidate = property.value;
			if (typeof candidate !== "function") return void 0;
			const Constructor = candidate;
			let provider = get(Constructor);
			if (!provider) {
				const supportedLocalesOf = formatterMethod(Constructor, "supportedLocalesOf");
				const resolvedOptions = formatterMethod(ownDataProperty(Constructor, "prototype")?.value, "resolvedOptions");
				if (typeof supportedLocalesOf !== "function" || typeof resolvedOptions !== "function") return void 0;
				provider = {
					Constructor,
					supportedLocalesOf,
					resolvedOptions
				};
				set(Constructor, provider);
			}
			current = provider;
			return provider;
		} catch {
			return;
		}
	};
	read();
	return read;
}
const readCollator = retainFormatter("Collator");
const readNumberFormat = retainFormatter("NumberFormat");
const lookupOptions = {
	__proto__: null,
	localeMatcher: "lookup"
};
function collationsOfLocale(loc) {
	const { collation, locale } = getInternalSlots(loc);
	if (collation !== void 0) return [collation];
	try {
		const provider = readCollator();
		if (!provider || !apply(provider.supportedLocalesOf, provider.Constructor, [[locale], lookupOptions]).length) return ["emoji", "eor"];
		const { Constructor, resolvedOptions } = provider;
		const candidates = supportedValuesOf("collation");
		const result = [];
		for (let index = 0; index < candidates.length; index++) {
			const value = candidates[index];
			if (value === "standard" || value === "search") continue;
			const formatter = new Constructor(locale, {
				__proto__: null,
				localeMatcher: "lookup",
				collation: value
			});
			if (ownDataProperty(apply(resolvedOptions, formatter, []), "collation")?.value === value) setDataProperty(result, result.length, value);
		}
		return result;
	} catch {
		return ["emoji", "eor"];
	}
}
function hourCyclesOfLocale(loc) {
	const { hourCycle, locale } = getInternalSlots(loc);
	if (hourCycle !== void 0) return [hourCycle];
	const { region, regionOverride } = regionPreference(loc);
	return getHourCyclesPreferenceDataForLocaleOrRegion(parseUnicodeLanguageId(locale).lang, region, regionOverride);
}
// CLDR 47 default and alternate numeric systems that differ from the parent locale.
const numberingPreferences = {
	__proto__: null,
	"ar": "latn arab",
	"ar-BH": "arab",
	"ar-DJ": "arab",
	"ar-EG": "arab",
	"ar-ER": "arab",
	"ar-IL": "arab",
	"ar-IQ": "arab",
	"ar-JO": "arab",
	"ar-KM": "arab",
	"ar-KW": "arab",
	"ar-LB": "arab",
	"ar-MR": "arab",
	"ar-OM": "arab",
	"ar-PS": "arab",
	"ar-QA": "arab",
	"ar-SA": "arab",
	"ar-SD": "arab",
	"ar-SO": "arab",
	"ar-SS": "arab",
	"ar-SY": "arab",
	"ar-TD": "arab",
	"ar-YE": "arab",
	"as": "beng",
	"az-Arab": "arabext",
	"bgc": "deva latn",
	"bgn": "arabext",
	"bho": "deva latn",
	"bm-Nkoo": "latn nkoo",
	"bn": "beng",
	"bo": "latn tibt",
	"brx": "latn deva",
	"ccp": "cakm",
	"ckb": "arab",
	"doi": "latn deva",
	"dv": "latn arab",
	"dz": "tibt",
	"fa": "arabext",
	"ff-Adlm": "adlm",
	"gu": "latn gujr",
	"ha-Arab": "latn arab",
	"hi": "latn deva",
	"hi-Latn": "latn",
	"hnj": "hmnp latn",
	"jv": "latn java",
	"km": "latn khmr",
	"kn": "latn knda",
	"kok": "latn deva",
	"kok-Latn": "latn",
	"ks": "arabext",
	"ks-Deva": "latn",
	"kxv-Deva": "latn deva",
	"kxv-Orya": "latn orya",
	"kxv-Telu": "latn telu",
	"lo": "latn laoo",
	"lrc": "arabext",
	"mai": "latn deva",
	"ml": "latn mlym",
	"mn-Mong": "latn mong",
	"mni": "beng latn",
	"mni-Mtei": "mtei latn",
	"mr": "deva",
	"my": "mymr",
	"mzn": "arabext",
	"ne": "deva",
	"nqo": "nkoo",
	"or": "latn orya",
	"pa": "latn guru",
	"pa-Arab": "arabext",
	"ps": "arabext",
	"raj": "deva latn",
	"sa": "deva",
	"sat": "olck latn",
	"sat-Deva": "deva latn",
	"sd": "arab",
	"sd-Deva": "latn",
	"sdh": "arab",
	"ta": "latn tamldec",
	"te": "latn telu",
	"th": "latn thai",
	"ug": "latn arabext",
	"ur": "latn arabext",
	"ur-IN": "arabext",
	"uz-Arab": "arabext",
	"vai": "latn vaii",
	"xnr": "latn deva",
	"yue": "latn hanidec",
	"zh": "latn hanidec",
	"zh-Latn": "latn",
};

function numberingSystemsOfLocale(loc) {
	const { numberingSystem, locale } = getInternalSlots(loc);
	if (numberingSystem !== void 0) return [numberingSystem];
	try {
		const provider = readNumberFormat();
		if (provider && apply(provider.supportedLocalesOf, provider.Constructor, [[locale], lookupOptions]).length) {
			const formatter = new provider.Constructor(locale, lookupOptions);
			const system = ownDataProperty(apply(provider.resolvedOptions, formatter, []), "numberingSystem")?.value;
			if (typeof system === "string") {
				const {lang, script, region} = parseUnicodeLanguageId(locale);
				const preferred = (script && region && numberingPreferences[`${lang}-${script}-${region}`]) ??
					(script && numberingPreferences[`${lang}-${script}`]) ??
					(region && numberingPreferences[`${lang}-${region}`]) ?? numberingPreferences[lang];
				return preferred ? splitSubtags(preferred, " ") : [system];
			}
		}
	} catch {}
	return ["latn"];
}
function timeZonesOfLocale(loc) {
	const locale = getInternalSlots(loc).locale;
	const region = parseUnicodeLanguageId(locale).region;
	if (!region) return;
	return getTimeZonePreferenceForRegion(region);
}
function characterDirectionOfLocale(loc) {
	const locale = getInternalSlots(loc).locale;
	let script = parseUnicodeLanguageId(locale).script;
	if (script === void 0) try {
		script = parseUnicodeLanguageId(addLikelySubtags(locale)).script;
	} catch {
		return;
	}
	return scriptDirections(script);
}
function canonicalSubdivisionRegion(extension, key) {
	const keywords = extension?.keywords;
	if (!keywords) return void 0;
	for (let index = 0; index < keywords.length; index++) {
		const keyword = keywords[index];
		if (keyword[0] !== key) continue;
		const value = keyword[1];
		if (value === void 0) return void 0;
		if (apply(indexOf, value, ["-"]) !== -1) return void 0;
		let region = apply(slice, value, [0, 2]);
		if (!isUnicodeRegionSubtag(region)) {
			region = apply(slice, value, [0, 3]);
			if (!isUnicodeRegionSubtag(region)) return void 0;
		}
		const suffixLength = value.length - region.length;
		if (suffixLength < 1 || suffixLength > 4) return void 0;
		const tag = getCanonicalLocales(`und-${region}`)[0];
		return parseUnicodeLanguageId(tag).region;
	}
}
function regionPreference(loc) {
	const { locale } = getInternalSlots(loc);
	const ast = parseUnicodeLocaleId(locale);
	const extension = findUnicodeExtension(ast.extensions);
	let region = ast.lang.region ?? canonicalSubdivisionRegion(extension, "sd");
	if (region === void 0) {
		let maximal = locale;
		try {
			maximal = addLikelySubtags(locale);
		} catch {}
		region = parseUnicodeLanguageId(getCanonicalLocales(maximal)[0]).region;
	}
	return {
		region: region ?? "001",
		regionOverride: canonicalSubdivisionRegion(extension, "rg")
	};
}
function weekInfoOfLocale(loc) {
	const { region, regionOverride } = regionPreference(loc);
	return getWeekDataForRegion(region, regionOverride);
}
const TABLE_1 = [
	"sun",
	"mon",
	"tue",
	"wed",
	"thu",
	"fri",
	"sat"
];
function weekdayToString(fw) {
	return fw.length === 1 && fw >= "0" && fw <= "7" ? TABLE_1[numberFrom(fw) % 7] : fw;
}
var Locale = class Locale extends null {
	constructor(tag, opts) {
		const internalSlots = createObject(null);
		const receiver = createLocale(new.target, internalSlots);
		if (tag === void 0) throw new TypeErrorConstructor$1("First argument to Intl.Locale constructor can't be empty or missing");
		if (typeof tag !== "string") {
			if (!IsObject(tag)) throw new TypeErrorConstructor$1("tag must be a string or object");
			tag = localeSlots(tag)?.locale ?? ToString(tag);
		}

		const options = CoerceOptionsToObject(opts);
		tag = applyOptionsToTag(tag, options);
		const opt = createObject(null);
		const calendar = GetOption(options, "calendar", "string", void 0, void 0);
		if (calendar !== void 0) {
			if (!IsUnicodeLocaleIdentifierType(calendar)) throw new RangeErrorConstructor("invalid calendar");
		}
		opt.ca = calendar;
		const collation = GetOption(options, "collation", "string", void 0, void 0);
		if (collation !== void 0) {
			if (!IsUnicodeLocaleIdentifierType(collation)) throw new RangeErrorConstructor("invalid collation");
		}
		opt.co = collation;
		let fw = GetOption(options, "firstDayOfWeek", "string", void 0, void 0);
		if (fw !== void 0) {
			fw = weekdayToString(fw);
			if (!IsUnicodeLocaleIdentifierType(fw)) throw new RangeErrorConstructor("Invalid firstDayOfWeek");
		}
		opt.fw = fw === void 0 ? void 0 : apply(lowerCase, fw, []);
		opt.hc = GetOption(options, "hourCycle", "string", [
			"h11",
			"h12",
			"h23",
			"h24"
		], void 0);
		opt.kf = GetOption(options, "caseFirst", "string", [
			"upper",
			"lower",
			"false"
		], void 0);
		const numeric = GetOption(options, "numeric", "boolean", void 0, void 0);
		opt.kn = numeric === void 0 ? void 0 : ToString(numeric);
		const numberingSystem = GetOption(options, "numberingSystem", "string", void 0, void 0);
		if (numberingSystem !== void 0) {
			if (!IsUnicodeLocaleIdentifierType(numberingSystem)) throw new RangeErrorConstructor("Invalid numberingSystem");
		}
		opt.nu = numberingSystem;
		const r = applyUnicodeExtensionToTag(tag, opt);
		internalSlots.locale = r.locale;
		internalSlots.calendar = r.ca;
		internalSlots.collation = r.co;
		internalSlots.firstDayOfWeek = r.fw;
		internalSlots.hourCycle = r.hc;
		internalSlots.caseFirst = r.kf;
		internalSlots.numeric = r.kn === "" || SameValue(r.kn, "true");
		internalSlots.numberingSystem = r.nu;
		internalSlots.initializedLocale = true;
		return receiver;
	}
	/**
	* https://www.unicode.org/reports/tr35/#Likely_Subtags
	*/
	maximize() {
		const locale = getInternalSlots(this).locale;
		try {
			const maximizedLocale = addLikelySubtags(locale);
			return new Locale(maximizedLocale);
		} catch {
			return new Locale(locale);
		}
	}
	/**
	* https://www.unicode.org/reports/tr35/#Likely_Subtags
	*/
	minimize() {
		const locale = getInternalSlots(this).locale;
		try {
			const minimizedLocale = removeLikelySubtags(locale);
			return new Locale(minimizedLocale);
		} catch {
			return new Locale(locale);
		}
	}
	toString() {
		const slots = getInternalSlots(this);
		if (!HasOwnProperty(slots, "initializedLocale")) throw new TypeErrorConstructor$1("Error uninitialized locale");
		return slots.locale;
	}
	get baseName() {
		const locale = getInternalSlots(this).locale;
		return emitUnicodeLanguageId(parseUnicodeLanguageId(locale));
	}
	get calendar() {
		return getInternalSlots(this).calendar;
	}
	get collation() {
		return getInternalSlots(this).collation;
	}
	get caseFirst() {
		return getInternalSlots(this).caseFirst;
	}
	get numeric() {
		return getInternalSlots(this).numeric;
	}
	get numberingSystem() {
		return getInternalSlots(this).numberingSystem;
	}
	get language() {
		const locale = getInternalSlots(this).locale;
		return parseUnicodeLanguageId(locale).lang;
	}
	get script() {
		const locale = getInternalSlots(this).locale;
		return parseUnicodeLanguageId(locale).script;
	}
	get region() {
		const locale = getInternalSlots(this).locale;
		return parseUnicodeLanguageId(locale).region;
	}
	/**
	* Returns the variant subtags of the locale, or undefined if none exist.
	* Multiple variants are joined with hyphens in alphabetical order.
	*
	* Added in ECMA-402 via PR #960 to align with other subtag accessors.
	* @see https://tc39.es/ecma402/#sec-Intl.Locale.prototype.variants
	* @see https://github.com/tc39/ecma402/pull/960
	* @see https://github.com/tc39/ecma402/issues/900
	*/
	get variants() {
		const locale = getInternalSlots(this).locale;
		const variants = parseUnicodeLanguageId(locale).variants;
		if (!variants || variants.length === 0) return;
		return apply(join, variants, ["-"]);
	}
	get firstDayOfWeek() {
		const internalSlots = getInternalSlots(this);
		if (!HasOwnProperty(internalSlots, "initializedLocale")) throw new TypeErrorConstructor$1("Error uninitialized locale");
		return internalSlots.firstDayOfWeek;
	}
	get hourCycle() {
		const internalSlots = getInternalSlots(this);
		if (!HasOwnProperty(internalSlots, "initializedLocale")) throw new TypeErrorConstructor$1("Error uninitialized locale");
		return internalSlots.hourCycle;
	}
	getCalendars() {
		return calendarsOfLocale(this);
	}
	getCollations() {
		return collationsOfLocale(this);
	}
	getHourCycles() {
		if (!HasOwnProperty(getInternalSlots(this), "initializedLocale")) throw new TypeErrorConstructor$1("Error uninitialized locale");
		return hourCyclesOfLocale(this);
	}
	getNumberingSystems() {
		return numberingSystemsOfLocale(this);
	}
	getTimeZones() {
		return timeZonesOfLocale(this);
	}
	getTextInfo() {
		return { direction: characterDirectionOfLocale(this) };
	}
	/**
	* https://developer.mozilla.org/en-US/docs/Web/JavaScript/Reference/Global_Objects/Intl/Locale/getWeekInfo
	* ECMA-402 §15.3.22 Intl.Locale.prototype.getWeekInfo, steps 3–7.
	* https://tc39.es/ecma402/#sec-Intl.Locale.prototype.getWeekInfo
	*/
	getWeekInfo() {
		const internalSlots = getInternalSlots(this);
		if (!HasOwnProperty(internalSlots, "initializedLocale")) throw new TypeErrorConstructor$1("Error uninitialized locale");
		const wi = weekInfoOfLocale(this);
		const fw = internalSlots.firstDayOfWeek;
		const day = arrayIndexOf(TABLE_1, fw);
		const weekend = [];
		for (let index = 0; index < wi.weekend.length; index++) setDataProperty(weekend, index, wi.weekend[index]);
		return {
			firstDay: day === -1 ? wi.firstDay : day || 7,
			weekend
		};
	}
};
Object.setPrototypeOf(Locale.prototype, Object.prototype);
try {
	if (typeof Symbol !== "undefined") Object.defineProperty(Locale.prototype, Symbol.toStringTag, {
		value: "Intl.Locale",
		writable: false,
		enumerable: false,
		configurable: true
	});
	Object.defineProperty(Locale.prototype.constructor, "length", {
		value: 1,
		writable: false,
		enumerable: false,
		configurable: true
	});
} catch {}
return Locale;
