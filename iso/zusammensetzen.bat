@echo off
cd /d "%~dp0"
echo Setze die ISO zusammen, das dauert kurz...
copy /b leonos-1.0-amd64.iso.teil00+leonos-1.0-amd64.iso.teil01+leonos-1.0-amd64.iso.teil02+leonos-1.0-amd64.iso.teil03+leonos-1.0-amd64.iso.teil04+leonos-1.0-amd64.iso.teil05+leonos-1.0-amd64.iso.teil06+leonos-1.0-amd64.iso.teil07+leonos-1.0-amd64.iso.teil08+leonos-1.0-amd64.iso.teil09+leonos-1.0-amd64.iso.teil10+leonos-1.0-amd64.iso.teil11+leonos-1.0-amd64.iso.teil12+leonos-1.0-amd64.iso.teil13+leonos-1.0-amd64.iso.teil14+leonos-1.0-amd64.iso.teil15+leonos-1.0-amd64.iso.teil16+leonos-1.0-amd64.iso.teil17+leonos-1.0-amd64.iso.teil18+leonos-1.0-amd64.iso.teil19+leonos-1.0-amd64.iso.teil20+leonos-1.0-amd64.iso.teil21+leonos-1.0-amd64.iso.teil22+leonos-1.0-amd64.iso.teil23+leonos-1.0-amd64.iso.teil24+leonos-1.0-amd64.iso.teil25+leonos-1.0-amd64.iso.teil26+leonos-1.0-amd64.iso.teil27+leonos-1.0-amd64.iso.teil28+leonos-1.0-amd64.iso.teil29+leonos-1.0-amd64.iso.teil30+leonos-1.0-amd64.iso.teil31+leonos-1.0-amd64.iso.teil32+leonos-1.0-amd64.iso.teil33+leonos-1.0-amd64.iso.teil34 leonos-1.0-amd64.iso >nul || goto fehler
certutil -hashfile leonos-1.0-amd64.iso SHA256 | findstr /i def7f6845554d9c2d3aa504ae30bbe6b105aed1bbf11f9abb42fd7b1d4abb128 >nul || goto fehler
echo Fertig: leonos-1.0-amd64.iso ist vollstaendig.
pause
exit /b 0
:fehler
echo FEHLER: Die ISO ist unvollstaendig. Bitte das ZIP neu herunterladen.
pause
exit /b 1
