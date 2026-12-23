function clear(varargin)
%SIMULINK.SDI.CLEAR Efface toutes les données de l'inspecteur.
%   SIMULINK.SDI.CLEAR efface tous les passages, archives comprises, et
%   tous les tracés. Les préférences restent :
%   SIMULINK.SDI.CLEARPREFERENCES les remet à leur défaut.
%   SIMULINK.SDI.CLEAR(Export=TF) est admis ; les données d'une simulation
%   sont déjà dans l'espace de travail, et TF ne change rien ici.
%
%   Exemple :
%      Simulink.sdi.createRun('Essai');
%      Simulink.sdi.clear;
%      Simulink.sdi.getRunCount                 % 0
%
%   Voir aussi SIMULINK.SDI.DELETERUN, SIMULINK.SDI.CLEARALLSUBPLOTS,
%   SIMULINK.SDI.CLEARPREFERENCES.
    if nargin > 0
        matlibre_sdi_options(varargin, struct('Export', true));
    end
    for id = Simulink.sdi.getAllRunIDs().'
        matlibre_sdi_depot('retirer', id);
    end
    matlibre_sdi_depot('recompter');
    matlibre_sdi_depot('poser', 'comparaison', []);
end
