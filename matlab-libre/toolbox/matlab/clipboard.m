function texte = clipboard(action, donnees)
%CLIPBOARD Copie du texte dans le presse-papiers, ou l'y prend.
%   CLIPBOARD('copy',X) y met X : un texte tel quel, sinon ce qu'en donne
%   MAT2STR, pour un tableau, ou l'affichage de X.
%   T = CLIPBOARD('paste') rend le texte qui s'y trouve, ou '' s'il n'y en
%   a pas.
%
%   Dans le bureau, c'est le presse-papiers du système, que partagent les
%   autres programmes. En console, MatLibre n'y a pas accès : le texte
%   reste dans la session.
%
%   Exemple :
%      clipboard('copy', 'bonjour');
%      clipboard('paste')              % 'bonjour'
%
%   Voir aussi MAT2STR, INPUT, FPRINTF.
    persistent interne
    if nargin < 1
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    action = validatestring(action, {'copy', 'paste'}, 'clipboard');
    if strcmp(action, 'paste')
        texte = '';
        if matlibre_avec_bureau()
            r = matlibre_dialogue(struct('Genre', 'coller'));
            texte = r.Textes{1};
        elseif ~isempty(interne)
            texte = interne;
        end
        return
    end
    if nargin < 2
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    if ischar(donnees) && (isrow(donnees) || isempty(donnees))
        t = donnees;
    elseif isstring(donnees) || iscellstr(donnees)
        t = strjoin(cellstr(donnees), newline);
    elseif (isnumeric(donnees) || islogical(donnees) || ischar(donnees)) && ismatrix(donnees)
        t = mat2str(donnees);
    else
        t = strtrim(evalc('disp(donnees)'));
    end
    t = char(t);
    if matlibre_avec_bureau()
        d = struct('Genre', 'copier');
        d.Valeurs = {t};
        matlibre_dialogue(d);
    else
        interne = t;
    end
end
