function msg = nargchk(minimum, maximum, n, genre)
%NARGCHK Vérifie un nombre d'arguments (ancienne forme de NARGINCHK).
%   MSG = NARGCHK(MIN,MAX,N) rend le texte d'une erreur si N n'est pas
%   entre MIN et MAX, et [] sinon. NARGCHK(MIN,MAX,N,'struct') rend, au
%   lieu du texte, une structure de champs message et identifier, que
%   ERROR accepte telle quelle ; 'string' est la forme par défaut.
%
%   NARGINCHK, plus récente, lève l'erreur elle-même.
%
%   Exemple :
%      nargchk(1, 2, 0)                % 'Not enough input arguments.'
%      isempty(nargchk(1, 2, 2))       % 1
%
%   Voir aussi NARGINCHK, NARGOUTCHK, NARGIN, ERROR.
    if nargin < 3
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    if nargin < 4
        genre = 'string';
    end
    genre = validatestring(genre, {'string', 'struct'});
    msg = [];
    if n < minimum
        msg = struct('message', 'Not enough input arguments.', ...
                     'identifier', 'MATLAB:nargchk:notEnoughInputs');
    elseif n > maximum
        msg = struct('message', 'Too many input arguments.', ...
                     'identifier', 'MATLAB:nargchk:tooManyInputs');
    elseif strcmp(genre, 'struct')
        msg = struct('message', {}, 'identifier', {});
        msg = reshape(msg, 0, 1);
    end
    if strcmp(genre, 'string') && ~isempty(msg)
        msg = msg.message;
    end
end
