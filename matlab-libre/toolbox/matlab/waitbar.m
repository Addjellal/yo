function f = waitbar(x, varargin)
%WAITBAR Barre d'attente.
%   F = WAITBAR(X,MESSAGE) ouvre une barre d'attente non modale remplie à
%   la fraction X (entre 0 et 1) et rend son objet Figure.
%   F = WAITBAR(X,MESSAGE,Nom,Valeur,...) la règle : 'Name' (le titre),
%   'CreateCancelBtn' (un rappel : il ajoute un bouton Cancel, et il
%   devient aussi le CloseRequestFcn de la figure ; DELETE(F) la ferme
%   alors), et les autres propriétés de figure.
%   WAITBAR(X,F) avance la barre F ; WAITBAR(X,F,MESSAGE) change aussi son
%   message ; WAITBAR(X) avance la barre la plus récente.
%
%   La barre se repeint pendant la boucle qui l'avance, comme après un
%   DRAWNOW ; les rappels en attente (le bouton Cancel) passent à ce
%   moment-là.
%
%   Exemple :
%      f = waitbar(0, 'Calcul...');
%      for k = 1:5
%          waitbar(k / 5, f, sprintf('Étape %d sur 5', k));
%      end
%      close(f)
%
%   Voir aussi MSGBOX, UIWAIT, DRAWNOW.
    if nargin < 1
        error('MATLAB:narginchk:notEnoughInputs', 'Not enough input arguments.');
    end
    if ~isnumeric(x) || ~isscalar(x)
        error('MATLAB:waitbar:InvalidFirstInput', 'The first input must be a number.');
    end
    reste = varargin;
    cible = [];
    message = [];
    if ~isempty(reste) && (isa(reste{1}, 'matlab.ui.Figure') || ...
                           (isnumeric(reste{1}) && ~isempty(reste{1})))
        cible = reste{1};
        reste(1) = [];
        if ~isempty(reste)
            message = reste{1};
            reste(1) = [];
        end
    elseif ~isempty(reste)
        message = reste{1};
        reste(1) = [];
    elseif isempty(reste)
        cible = matlibre_jauge_courante();
        if isempty(cible)
            error('MATLAB:waitbar:NoWaitbar', 'There is no wait bar to update.');
        end
    end
    nom = '';
    annuler = [];
    autres = {};
    if mod(numel(reste), 2) ~= 0
        error('MATLAB:waitbar:PairedArgs', 'Invalid parameter/value pair arguments.');
    end
    for k = 1:2:numel(reste)
        cle = char(reste{k});
        if strcmpi(cle, 'Name')
            nom = char(reste{k + 1});
        elseif strcmpi(cle, 'CreateCancelBtn')
            annuler = reste{k + 1};
        else
            autres(end + 1:end + 2) = reste(k:k + 1); %#ok<AGROW>
        end
    end
    h = matlibre_jauge(x, message, cible, nom, annuler);
    if ~isempty(autres) && isempty(cible)
        set(h, autres{:});
    end
    drawnow;
    if nargout > 0
        f = h;
    end
end
