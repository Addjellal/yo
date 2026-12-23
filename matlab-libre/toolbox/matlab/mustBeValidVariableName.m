function mustBeValidVariableName(nom)
%MUSTBEVALIDVARIABLENAME Exige un nom de variable valide.
%   MUSTBEVALIDVARIABLENAME(NOM) lève une erreur, qui les nomme, si l'un
%   des textes de NOM ne peut pas nommer une variable.
%
%   Exemple :
%      mustBeValidVariableName('vitesse');       % passe
%      mustBeValidVariableName(["a1" "b_2"]);    % passe
%
%   Voir aussi MUSTBENONZEROLENGTHTEXT, ISVARNAME.
    mustBeNonzeroLengthText(nom);
    noms = cellstr(nom);
    faux = noms(~cellfun(@isvarname, noms));
    matlibre_valider(isempty(faux), 'MATLAB:validators:mustBeValidVariableName', 'These are not valid variable names: %s.', ...
                     strjoin(strcat('''', faux(:)', ''''), ', '));
end
