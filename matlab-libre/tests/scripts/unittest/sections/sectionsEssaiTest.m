% Script de test a sections, pour test_unittest.
%
%   Exemple :
%      % runtests('sectionsEssaiTest')
angles = [30 60 90];
compteur = 1;
for k = 1:2
    %% une ligne de commentaire dans une boucle n'ouvre pas de section
    compteur = compteur + 0;
end

%% Test 1: sum of angles
assert(sum(angles) == 180)
compteur = compteur + 1;

%% Test 2: les variables partagees sont remises
assert(compteur == 1)
assert(~exist('locale', 'var'))

%% Test 3: 30-60-90 triangle
locale = double_(30);
assert(locale == 61, 'trente et une')

%%
assert(true)

function y = double_(x)
%% un titre dans une fonction locale ne compte pas
    y = 2 * x;
end
