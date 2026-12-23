% test_interface.m — fonctions imbriquées et construction d'applications.
% Les rappels d'une application MATLAB s'appuient sur les fonctions
% imbriquées : elles partagent l'espace de travail de la fonction qui les
% contient, y compris après son retour. C'est ce qui est vérifié ici.
disp('--- interface ---');
addpath(fullfile(fileparts(mfilename('fullpath')), 'imbriquees'));

%% -------------------------------------------------- fonctions imbriquées
[suivant, lire, instantane] = compteurImbrique(10);
assert(lire() == 10);
assert(suivant() == 11);
assert(suivant() == 12);
assert(lire() == 12);            % la poignée imbriquée voit la même variable
assert(suivant(5) == 17);
assert(lire() == 17);
% Une fonction anonyme, elle, a capturé la valeur de départ : c'est la
% distinction que fait MATLAB entre capture par valeur et partage.
assert(instantane() == 10);

% Deux compteurs sont indépendants : chaque appel crée son espace.
[suivant2, lire2] = compteurImbrique(0);
assert(suivant2() == 1);
assert(lire2() == 1);
assert(lire() == 17);

% Une fonction imbriquée modifie la variable de sa parente pendant l'appel.
assert(accumuleImbrique([1 2 3 4]) == 10);
assert(accumuleImbrique([]) == 0);
% Le corps reprend apres une fonction imbriquee : (1 + 10) * 2. Le
% fichier ne s'analysait pas (« Unexpected token at file level »).
assert(imbriqueeAuMilieu(1) == 22);

%% ------------------------------------ application complète, avec rappels
% Les composants eux-mêmes sont vérifiés dans test_uifigure.m ; ici, une
% application dont les rappels sont des fonctions imbriquées.
app = appCompteur();
assert(strcmp(app.etiquette.Text, '0'));
matlibre_declencher_controle(app.bouton);
assert(strcmp(app.etiquette.Text, '1'));
matlibre_declencher_controle(app.bouton);
assert(strcmp(app.etiquette.Text, '2'));
app.curseur.Value = 3;
matlibre_declencher_controle(app.bouton);
assert(strcmp(app.etiquette.Text, '5'));    % 2 + 3

% Fermer la fenêtre emporte ses composants.
close(app.figure);
assert(~isvalid(app.figure) && ~isvalid(app.bouton) && ~isvalid(app.etiquette));

disp('interface : toutes les verifications passent');
