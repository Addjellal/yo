% test_fonctions_courantes.m — fonctions de MATLAB ajoutées par familles.
% Les valeurs attendues viennent des exemples des pages de MathWorks, ou de
% numpy, scipy et mpmath quand un commentaire le dit.
disp('--- fonctions courantes ---');
pres = @(a, b, t) isequal(size(a), size(b)) && all(abs(a(:) - b(:)) <= t);

%% zeros, ones, eye, rand d'apres un modele : 'like'
assert(isequal(size(zeros(2, 3, 'like', 0.3)), [2 3]) && isa(ones(2, 'like', single(1)), 'single'));
assert(isa(zeros('like', int8([1 2])), 'int8') && isscalar(zeros('like', int8([1 2]))));
assert(~isreal(zeros(1, 2, 'like', 1i)) && isequal(eye(2, 'like', uint8(3)), uint8(eye(2))));
Z = zeros(2, 3, 'like', sparse(1));
assert(issparse(Z) && isequal(size(Z), [2 3]) && issparse(eye(2, 'like', sparse(1))));
assert(isa(rand(1, 2, 'like', single(3)), 'single'));
refus(@() zeros(2, 'like', {1}), 'MATLAB:like:UnsupportedClass');

disp('fonctions courantes : toutes les verifications passent');

function refus(action, identifiant)
% L'action doit échouer, avec cet identifiant.
    try
        action();
    catch e
        assert(strcmp(e.identifier, identifiant), ...
               sprintf('%s attendu, %s obtenu : %s', identifiant, e.identifier, e.message));
        return
    end
    error('test:pasDErreur', 'Aucune erreur, %s attendu.', identifiant);
end
