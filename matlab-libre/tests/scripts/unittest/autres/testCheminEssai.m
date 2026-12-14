% Script de test : il tourne sous son nom, dans son dossier.
[dossier, nom] = fileparts(mfilename('fullpath'));
assert(strcmp(nom, 'testCheminEssai'));
assert(strcmp(pwd, dossier));
