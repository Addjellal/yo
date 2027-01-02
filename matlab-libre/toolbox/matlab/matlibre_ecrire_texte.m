function matlibre_ecrire_texte(fonction, textes, sontTextes, o)
%MATLIBRE_ECRIRE_TEXTE Écrit une grille de textes dans un fichier délimité.
%   MATLIBRE_ECRIRE_TEXTE(FONCTION,TEXTES,SONTTEXTES,O) écrit la cellule
%   TEXTES, une rangée par ligne, selon les options O. SONTTEXTES dit
%   quelles cases sont du texte, que l'option 'QuoteStrings' peut mettre
%   entre guillemets : 'minimal' le fait quand une case contient le
%   séparateur, une fin de ligne ou un guillemet.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      f = [tempname '.csv'];
%      o = matlibre_ecrire_options('writecell', f, {});
%      matlibre_ecrire_texte('writecell', {'a,b', '1'}, [true false], o);
%      strtrim(fileread(f))      % '"a,b",1'
%      delete(f);
%
%   Voir aussi WRITEMATRIX, WRITECELL, WRITETABLE.
    if strcmp(o.WriteMode, 'append')
        fid = fopen(o.Fichier, 'a', 'n', char(o.Encoding));
    else
        fid = fopen(o.Fichier, 'w', 'n', char(o.Encoding));
    end
    if fid < 0
        error(['MATLAB:' fonction ':CannotOpenFile'], ...
              'Unable to open ''%s'' for writing.', o.Fichier);
    end
    if ~strcmp(o.QuoteStrings, 'none')
        aCiter = find(sontTextes);
        for k = aCiter(:)'
            t = textes{k};
            if strcmp(o.QuoteStrings, 'all') || any(t == '"') || ...
                    any(t == sprintf('\n')) || any(t == sprintf('\r')) || ...
                    (~isempty(o.Delimiter) && contains(t, o.Delimiter))
                textes{k} = ['"' strrep(t, '"', '""') '"'];
            end
        end
    end
    for i = 1:size(textes, 1)
        fprintf(fid, '%s\n', strjoin(textes(i, :), o.Delimiter));
    end
    fclose(fid);
end
