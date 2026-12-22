function res = base64encode(V)
%BASE64ENCODE Écrit des octets en base 64.
%   RES = matlab.net.base64encode(V) rend la chaîne qui code V en base 64
%   (RFC 4648, section 4) : trois octets y font quatre caractères parmi
%   A-Z, a-z, 0-9, + et /, et des « = » complètent la fin. V est un texte,
%   dont les octets sont ceux de l'UTF-8, ou un vecteur de nombres entiers
%   de 0 à 255.
%
%   Exemple :
%      matlab.net.base64encode('Bonjour')          % "Qm9uam91cg=="
%      matlab.net.base64encode(uint8([1 2 3]))     % "AQID"
%
%   Voir aussi matlab.net.base64decode, UNICODE2NATIVE.
    if nargin < 1
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    if ischar(V) || (isstring(V) && isscalar(V))
        octets = double(unicode2native(char(V), 'UTF-8'));
    elseif isnumeric(V) && isreal(V) && (isvector(V) || isempty(V)) && ...
            all(V(:) >= 0 & V(:) <= 255 & V(:) == fix(V(:)))
        octets = double(V);
    else
        error('MATLAB:net:base64encode:invalidInput', ...
              'V must be text or a vector of integers from 0 to 255.');
    end
    octets = reshape(octets, 1, []);
    manque = mod(-numel(octets), 3);
    o = reshape([octets zeros(1, manque)], 3, []);
    quatre = [floor(o(1, :) / 4); ...
              mod(o(1, :), 4) * 16 + floor(o(2, :) / 16); ...
              mod(o(2, :), 16) * 4 + floor(o(3, :) / 64); ...
              mod(o(3, :), 64)];
    alphabet = ['A':'Z' 'a':'z' '0':'9' '+/'];
    c = reshape(alphabet(quatre(:) + 1), 1, []);
    c(end - manque + 1:end) = '=';
    res = string(c);
end
