function d = configureDictionary(typeCle, typeValeur)
%CONFIGUREDICTIONARY Dictionnaire sans entrée, dont les types sont fixés.
%   D = CONFIGUREDICTIONARY(TYPECLE,TYPEVALEUR) crée un dictionnaire vide
%   dont les clés et les valeurs seront des classes nommées. 'char' vaut
%   'string', comme pour DICTIONARY.
%
%   Exemple :
%      d = configureDictionary("string", "double");
%      isConfigured(d)                 % 1
%      d("a") = 1;
%      numEntries(d)                   % 1
%
%   Voir aussi DICTIONARY, TYPES, ISCONFIGURED.
    d = dictionary(colonneVide(typeCle), colonneVide(typeValeur));
end

function v = colonneVide(type)
    type = char(type);
    if strcmp(type, 'char'), type = 'string'; end
    if ~isvarname(strrep(type, '.', '_'))
        error('MATLAB:dictionary:InvalidType', '''%s'' is not a class name.', type);
    end
    v = eval([type '.empty(0, 1)']);
end
