function f = helpdlg(message, titre)
%HELPDLG Boîte d'aide.
%   HELPDLG ouvre une boîte non modale de titre 'Help Dialog' qui montre
%   'This is the default help', comme dans MATLAB.
%   HELPDLG(MESSAGE) montre MESSAGE avec l'icône d'aide et un bouton OK.
%   HELPDLG(MESSAGE,TITRE) lui donne un titre. Si une boîte d'aide de même
%   titre est ouverte, elle est reprise et son message change.
%   F = HELPDLG(...) rend son objet Figure.
%
%   Sans bureau, le titre et le message s'écrivent sur la sortie.
%
%   Exemple :
%      f = helpdlg('Cliquez sur Calculer', 'Mode d''emploi');
%      close(f)
%
%   Voir aussi MSGBOX, ERRORDLG, WARNDLG, UIWAIT.
    if nargin < 1
        message = 'This is the default help';
    end
    if nargin < 2 || isempty(titre)
        titre = 'Help Dialog';
    end
    h = matlibre_boite('help', char(titre), message, 'help', 'non-modal');
    if nargout > 0
        f = h;
    end
end
