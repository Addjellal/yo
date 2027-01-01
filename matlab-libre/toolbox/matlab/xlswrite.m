function [etat, message] = xlswrite(nomFichier, A, varargin)
%XLSWRITE Écrit une matrice ou des cellules dans un classeur.
%   XLSWRITE(FICHIER,A) écrit A dans la première feuille, à partir de A1. Le
%   classeur est fait s'il manque ; sinon, ses autres cases et ses autres
%   feuilles restent. Sans extension, c'est .xlsx.
%   XLSWRITE(FICHIER,A,FEUILLE) choisit la feuille, par son nom ou son
%   numéro, et l'ajoute si elle manque, avec un avertissement ;
%   XLSWRITE(FICHIER,A,PLAGE) une plage de la première feuille, écrite avec
%   deux-points ; XLSWRITE(FICHIER,A,FEUILLE,PLAGE) les deux. Une plage plus
%   petite que A n'en reçoit que ce qui y tient ; plus grande, elle est
%   complétée par #N/A.
%
%   ETAT = XLSWRITE(...) rend vrai si l'écriture a réussi, et [ETAT,MESSAGE]
%   l'erreur ou l'avertissement, dans une structure.
%
%   Là où MATLAB sans Excel n'écrit qu'un fichier de texte, MatLibre écrit
%   un classeur. WRITEMATRIX, WRITECELL et WRITETABLE sont recommandées à la
%   place de XLSWRITE.
%
%   Exemple :
%      f = [tempname '.xlsx'];
%      xlswrite(f, [12.7 5.02; 1 2]);
%      xlsread(f)          % [12.7 5.02; 1 2]
%      delete(f);
%
%   Voir aussi WRITEMATRIX, WRITECELL, WRITETABLE, XLSREAD, SHEETNAMES.
    message = struct('message', '', 'identifier', '');
    nomFichier = char(nomFichier);
    [~, ~, ext] = fileparts(nomFichier);
    if isempty(ext), nomFichier = [nomFichier '.xlsx']; end
    feuille = '';
    plage = '';
    if isscalar(varargin)
        if ~isnumeric(varargin{1}) && any(char(varargin{1}) == ':')
            plage = varargin{1};
        else
            feuille = varargin{1};
        end
    elseif numel(varargin) > 1
        feuille = varargin{1};
        plage = varargin{2};
    end
    [ancien, ancienId] = lastwarn('');
    try
        if strcmpi(ext, '.csv')
            writematrix(A, nomFichier);
        else
            if ~iscell(A) && ~isnumeric(A) && ~islogical(A) && ~ischar(A) && ~isstring(A)
                error('MATLAB:xlswrite:InputClass', ...
                      'The input must be a numeric, character, string, or cell array.');
            end
            if ischar(A)
                % Une matrice de caractères : un caractère par case.
                A = num2cell(A);
            elseif iscell(A)
                % « silently leaves the corresponding cell empty »
                for k = 1:numel(A)
                    v = A{k};
                    texte = ischar(v) && (isrow(v) || isempty(v));
                    if ~texte && ~((isnumeric(v) || islogical(v) || isstring(v)) && isscalar(v))
                        A{k} = [];
                    end
                end
            end
            o = matlibre_ecrire_options('xlswrite', nomFichier, ...
                    {'FileType', 'spreadsheet', 'Sheet', feuille, 'Range', plage});
            matlibre_ecrire_classeur(A, o, true);
        end
        etat = true;
        [message.message, message.identifier] = lastwarn;
    catch e
        if nargout == 0, rethrow(e); end
        etat = false;
        message = struct('message', e.message, 'identifier', e.identifier);
    end
    if isempty(lastwarn), lastwarn(ancien, ancienId); end
    if nargout == 0, clear etat message, end
end
