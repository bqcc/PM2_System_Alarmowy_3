// Konwersja HTML -> PDF (A4) przez Chromium/Playwright z numeracją stron.
// Użycie: node html_do_pdf.js wejscie.html wyjscie.pdf
const path = require('path');
const { chromium } = require('playwright');

(async () => {
  const [wejscie, wyjscie] = process.argv.slice(2);
  if (!wejscie || !wyjscie) {
    console.error('Uzycie: node html_do_pdf.js wejscie.html wyjscie.pdf');
    process.exit(1);
  }
  const przegladarka = await chromium.launch();
  const strona = await przegladarka.newPage();
  await strona.goto('file://' + path.resolve(wejscie), { waitUntil: 'networkidle' });
  await strona.pdf({
    path: wyjscie,
    format: 'A4',
    printBackground: true,
    margin: { top: '18mm', bottom: '18mm', left: '16mm', right: '16mm' },
    displayHeaderFooter: true,
    headerTemplate: '<div style="font-size:7.5pt;color:#888;width:100%;padding:0 16mm;font-family:DejaVu Sans,sans-serif;">System alarmowy PIR &mdash; dokumentacja techniczna KM3</div>',
    footerTemplate: '<div style="font-size:7.5pt;color:#888;width:100%;padding:0 16mm;text-align:right;font-family:DejaVu Sans,sans-serif;">Strona <span class="pageNumber"></span> / <span class="totalPages"></span></div>',
  });
  await przegladarka.close();
})();
