function sfsave(modele, nouveau)
%SFSAVE Enregistre un modèle dans le dossier courant.
%   SFSAVE enregistre le modèle courant, SFSAVE NOM le modèle NOM, et
%   SFSAVE NOM NOUVEAU l'enregistre sous un autre nom. Le modèle doit être
%   chargé, et le dossier courant doit s'écrire.
%
%   Exemple :
%      ici = cd(tempdir);
%      sfnew essaiSfsave
%      sfsave essaiSfsave
%      exist('essaiSfsave.slx', 'file')   % 2
%      close_system('essaiSfsave', 0);
%      delete('essaiSfsave.slx');
%      cd(ici);
%
%   Voir aussi SFNEW, SAVE_SYSTEM.
    if nargin < 1
        modele = bdroot();
    end
    modele = char(modele);
    if nargin < 2
        nouveau = modele;
    end
    save_system(modele, fullfile(pwd(), [char(nouveau) '.slx']));
end
