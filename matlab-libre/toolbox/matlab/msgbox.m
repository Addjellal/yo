function f = msgbox(message, titre, icone, varargin)
%MSGBOX Boîte de message.
%   F = MSGBOX(MESSAGE) ouvre une boîte non modale qui montre MESSAGE (un
%   texte, une cellule de textes — une ligne chacun — ou un tableau de
%   chaînes) avec un bouton OK, et rend son objet Figure.
%   F = MSGBOX(MESSAGE,TITRE) lui donne un titre.
%   F = MSGBOX(MESSAGE,TITRE,ICONE) ajoute une icône : 'none' (défaut),
%   'help', 'warn', 'error', ou 'custom' suivi de ICONDATA et ICONCMAP.
%   F = MSGBOX(...,MODE) : 'non-modal' (défaut) ; 'modal' et 'replace'
%   remplacent la boîte de même titre ; une structure à champs
%   WindowStyle et Interpreter est acceptée aussi.
%
%   L'exécution continue pendant que la boîte est ouverte, même modale :
%   UIWAIT(MSGBOX(...)) attend qu'on la ferme. La boîte est une figure
%   faite de contrôles, comme dans MATLAB : CLOSE(F) ou DELETE(F) la
%   ferment. Sans bureau, le titre et le message s'écrivent sur la sortie.
%   Une icône 'custom' n'est pas dessinée (hors-fonctions.md).
%
%   Exemple :
%      f = msgbox('Calcul terminé', 'Succès');
%      class(f)                        % 'matlab.ui.Figure'
%      close(f)
%
%   Voir aussi ERRORDLG, WARNDLG, HELPDLG, QUESTDLG, UIWAIT.
    if nargin < 1
        message = '';
    end
    if nargin < 2 || isempty(titre)
        titre = '';
    end
    if nargin < 3 || isempty(icone)
        icone = 'none';
    end
    reste = varargin;
    if strcmpi(icone, 'custom')
        if numel(reste) >= 1
            reste(1) = [];
        end
        if numel(reste) >= 1 && isnumeric(reste{1})
            reste(1) = [];
        end
        icone = 'none';
    elseif ~any(strcmpi(icone, {'none', 'help', 'warn', 'error'}))
        % msgbox(message, titre, mode) : le troisième argument est un mode.
        reste = [{icone}, reste];
        icone = 'none';
    end
    f = matlibre_boite('msgbox', char(titre), message, lower(char(icone)), ...
                       matlibre_mode_boite(reste));
end
