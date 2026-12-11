function f = warndlg(message, titre, mode)
%WARNDLG Boîte d'avertissement.
%   F = WARNDLG(MESSAGE) ouvre une boîte non modale qui montre MESSAGE avec
%   l'icône 'warn' et un bouton OK, et rend son objet Figure. Le titre
%   par défaut est 'Warning Dialog', le message 'This is the default warning.', comme dans
%   MATLAB.
%   F = WARNDLG(MESSAGE,TITRE) lui donne un titre.
%   F = WARNDLG(MESSAGE,TITRE,MODE) : 'non-modal' (défaut) ; 'modal' et
%   'replace' remplacent la boîte de même titre ; une structure à champs
%   WindowStyle et Interpreter est acceptée aussi.
%
%   L'exécution continue pendant que la boîte est ouverte : UIWAIT(F)
%   attend qu'on la ferme. Sans bureau, le titre et le message s'écrivent
%   sur la sortie.
%
%   Exemple :
%      f = warndlg('Valeurs manquantes', 'Attention');
%      close(f)
%
%   Voir aussi MSGBOX, ERRORDLG, WARNDLG, HELPDLG, UIWAIT.
    if nargin < 1
        message = 'This is the default warning.';
    end
    if nargin < 2 || isempty(titre)
        titre = 'Warning Dialog';
    end
    reste = {};
    if nargin >= 3
        reste = {mode};
    end
    f = matlibre_boite('warndlg', char(titre), message, 'warn', matlibre_mode_boite(reste));
end
