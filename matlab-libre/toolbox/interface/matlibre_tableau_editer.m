function [donnees, neuve, avant, message] = matlibre_tableau_editer(donnees, i, j, saisie, format)
%MATLIBRE_TABLEAU_EDITER Écrit dans les données d'un UITABLE ce qu'on y tape.
%   [D,NEUVE,AVANT,MESSAGE] = MATLIBRE_TABLEAU_EDITER(D,I,J,SAISIE,FORMAT)
%   met SAISIE, un texte ou l'état logique d'une case à cocher, dans la case
%   (I,J) de D, une matrice, une cellule ou une table, dans le type que D et
%   le FORMAT de la colonne demandent. NEUVE est la valeur écrite, AVANT
%   celle qu'elle remplace. Si la saisie ne convient pas, D ne change pas,
%   NEUVE est vide et MESSAGE dit pourquoi.
%
%   Fonction interne : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      d = matlibre_tableau_editer([1 2; 3 4], 2, 1, '7.5', '');
%      d(2, 1)                         % 7.5
%      [d, v] = matlibre_tableau_editer({1, 'a'}, 1, 2, 'b', '');
%      v                               % 'b'
%
%   Voir aussi UITABLE, STR2DOUBLE.
    message = '';
    if istable(donnees)
        nom = donnees.Properties.VariableNames{j};
        colonne = donnees.(nom);
        [colonne, neuve, avant, message] = ...
            matlibre_tableau_editer(colonne, i, 1, saisie, '');
        if isempty(message)
            donnees.(nom) = colonne;
        end
        return
    end
    if iscell(donnees)
        avant = donnees{i, j};
        [neuve, message] = convertir(avant, saisie, format);
        if isempty(message)
            donnees{i, j} = neuve;
        end
        return
    end
    avant = donnees(i, j);
    [neuve, message] = convertir(avant, saisie, '');
    if ~isempty(message)
        return
    end
    if iscategorical(donnees) && ~any(strcmp(categories(donnees), saisie))
        donnees = addcats(donnees, saisie);
    end
    donnees(i, j) = neuve;
    neuve = donnees(i, j);
end

function [neuve, message] = convertir(avant, saisie, format)
    message = '';
    if islogical(saisie)
        neuve = saisie;
        if isnumeric(avant) && isempty(format)
            neuve = cast(saisie, class(avant));
        end
        return
    end
    if any(strcmp(format, {'char', 'popup'}))
        neuve = saisie;
        if isstring(avant)
            neuve = string(saisie);
        end
        return
    end
    if ~isempty(format) && ~strcmp(format, 'logical')
        neuve = str2double(saisie);
        if ~isnumeric(avant) || isempty(avant)
            return
        end
    end
    if isempty(avant) || ischar(avant)
        neuve = saisie;
    elseif isfloat(avant)
        neuve = cast(str2double(saisie), class(avant));
    elseif isnumeric(avant)
        neuve = str2double(saisie);
        if isnan(neuve)
            neuve = [];
            message = sprintf('Unable to convert ''%s'' to %s.', saisie, class(avant));
        else
            neuve = cast(neuve, class(avant));
        end
    elseif islogical(avant)
        rang = find(strcmpi(strtrim(saisie), {'0', '1', 'false', 'true'}), 1);
        if isempty(rang)
            neuve = [];
            message = sprintf('Unable to convert ''%s'' to logical.', saisie);
        else
            neuve = mod(rang, 2) == 0;
        end
    elseif isstring(avant)
        neuve = string(saisie);
    elseif iscategorical(avant)
        if any(strcmp(categories(avant), saisie))
            neuve = avant;
            neuve(1) = saisie;
        elseif isprotected(avant)
            neuve = [];
            message = sprintf('''%s'' is not a category of this protected categorical array.', ...
                              saisie);
        else
            neuve = addcats(avant, saisie);
            neuve(1) = saisie;
        end
    elseif isdatetime(avant)
        neuve = NaT;
        try
            lue = datetime(saisie, 'InputFormat', avant.Format);
            % Un jour qui n'existe pas, comme le 31 avril, déborde sur le
            % suivant : la date relue le trahit.
            lue.Format = avant.Format;
            if strcmpi(char(lue), strtrim(saisie))
                neuve = lue;
            end
        catch
        end
        neuve.Format = avant.Format;
    else
        neuve = [];
        message = sprintf('Cells of class %s cannot be edited.', class(avant));
    end
end
