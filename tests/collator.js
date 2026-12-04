// Bilingual profile. Comparison magnitudes are implementation-defined.
function equal(actual, expected) {
    if (actual !== expected) throw new Error(JSON.stringify(actual) + " differs from " + JSON.stringify(expected));
}
const {Collator} = Intl;
equal(Collator.supportedLocalesOf(["en","fr-CA","ja"]).join(","),"en,fr-CA");
equal(Collator("fr",{sensitivity:"base"}).compare("cœur","coeur"),0);
equal(Collator("fr").compare("école","e\u0301cole"),0);
equal(Math.sign(Collator("fr").compare("côte","coté")),1);
equal(Math.sign(Collator("fr-CA").compare("côte","coté")),-1);
equal(Math.sign(Collator("en",{caseFirst:"upper"}).compare("A","a")),-1);
equal(Collator("en",{ignorePunctuation:true}).compare("A-B","A B"),0);
const natural = new Collator("en-u-kn");
equal(natural.compare,natural.compare);
equal(Math.sign(natural.compare("file٢","file10")),-1);
equal(natural.compare("file００２","file2"),0);
equal(Math.sign(natural.compare("file100000000000000000001","file100000000000000000000")),1);
equal(natural.resolvedOptions().numeric,true);
equal(Collator("en-u-kn",{numeric:false}).resolvedOptions().locale,"en");
Intl.Collator = undefined;
equal("é".localeCompare("e","fr",{sensitivity:"base"}),0);
Intl.Collator = Collator;

equal(Collator.supportedLocalesOf(["de-DE","th-TH","ja"]).join(","),"de-DE,th-TH");
const phonebook = Collator("de-u-co-phonebk",{sensitivity:"base"});
equal(phonebook.compare("Müller","Mueller"),0);
equal(phonebook.compare("Mu\u0308ller","Mueller"),0);
equal(Math.sign(Collator("de",{usage:"search"}).compare("Ä","AE")),1);
equal(Math.sign(Collator("de").compare("Ä","AE")),-1);
equal(Collator("de-u-co-phonebk",{collation:"pinyin"}).resolvedOptions().collation,"phonebk");
const eor = Collator("de-u-co-phonebk",{collation:"eor",sensitivity:"base"});
equal(eor.resolvedOptions().locale,"de");
equal(eor.compare("ƀ","b"),0);
equal("กฯา".localeCompare("กา","th"),0);
equal("ก-า".localeCompare("กา","th",{ignorePunctuation:false}) < 0,true);
equal("เก".localeCompare("ขา","th") < 0,true);
equal("ก".localeCompare("A","th") < 0,true);
