function res = base64decode(V)
%BASE64DECODE Les octets d'un texte en base 64.
%   RES = matlab.net.base64decode(V) rend, en ligne et en uint8, les
%   octets que code le texte V en base 64 (RFC 4648, section 4). Les
%   caractères étrangers à la base 64, les fins de ligne par exemple, sont
%   ignorés, et la lecture s'arrête au premier « = ».
%   NATIVE2UNICODE rend le texte que forment ces octets.
%
%   Exemple :
%      matlab.net.base64decode('AQID')                       % 1 2 3
%      native2unicode(matlab.net.base64decode('Qm9uam91cg=='))
%                                                            % 'Bonjour'
%
%   Voir aussi matlab.net.base64encode, NATIVE2UNICODE.
    if nargin < 1
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    if ~(ischar(V) || (isstring(V) && isscalar(V)))
        error('MATLAB:net:base64decode:invalidInput', ...
              'V must be a character vector or a string scalar.');
    end
    c = double(reshape(char(V), 1, []));
    fin = find(c == '=', 1);
    if ~isempty(fin)
        c = c(1:fin - 1);
    end
    rang = -ones(1, 256);
    rang(double(['A':'Z' 'a':'z' '0':'9' '+/']) + 1) = 0:63;
    six = rang(min(c, 255) + 1);
    six = six(six >= 0);
    n = floor(numel(six) * 3 / 4);
    six(end + 1:4 * ceil(numel(six) / 4)) = 0;
    q = reshape(six, 4, []);
    o = [q(1, :) * 4 + floor(q(2, :) / 16); ...
         mod(q(2, :), 16) * 16 + floor(q(3, :) / 4); ...
         mod(q(3, :), 4) * 64 + q(4, :)];
    res = uint8(reshape(o(1:n), 1, []));
end
