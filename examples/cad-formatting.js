const amount = 1234.5;
const options = { style: "currency", currency: "CAD" };

for (const locale of ["en-CA", "fr-CA"]) {
    const formatter = new Intl.NumberFormat(locale, options);
    console.log(`${locale}: ${formatter.format(amount)}`);
}
