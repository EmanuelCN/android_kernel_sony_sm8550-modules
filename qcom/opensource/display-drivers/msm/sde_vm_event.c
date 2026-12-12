// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2023 Qualcomm Innovation Center, Inc. All rights reserved.
 * Copyright (c) 2020, The Linux Foundation. All rights reserved.
 */

#include <linux/sde_vm_event.h>
#include "msm_drv.h"

#if IS_ENABLED(CONFIG_DRM_SDE_VM)
void msm_vm_clients_init(struct msm_drm_private *priv)
{
	INIT_LIST_HEAD(&priv->vm_client_list);
	mutex_init(&priv->vm_client_lock);
}

void msm_vm_clients_cleanup(struct msm_drm_private *priv)
{
	struct msm_vm_client_entry *entry, *tmp;

	mutex_lock(&priv->vm_client_lock);
	list_for_each_entry_safe(entry, tmp, &priv->vm_client_list, list) {
		list_del(&entry->list);
		kfree(entry);
	}
	mutex_unlock(&priv->vm_client_lock);
}

int msm_register_vm_event(struct device *dev, struct device *client_dev,
			  struct msm_vm_ops *ops, void *priv_data)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct drm_device *ddev = platform_get_drvdata(pdev);
	struct msm_drm_private *priv = ddev->dev_private;
	struct msm_vm_client_entry *client_entry;

	if (!client_dev || !ops)
		return -EINVAL;

	client_entry = kzalloc(sizeof(*client_entry), GFP_KERNEL);
	if (!client_entry)
		return -ENOMEM;

	mutex_lock(&priv->vm_client_lock);

	memcpy(&client_entry->ops, ops, sizeof(*ops));
	client_entry->dev = client_dev;
	client_entry->data = priv_data;

	list_add(&client_entry->list, &priv->vm_client_list);

	mutex_unlock(&priv->vm_client_lock);

	return 0;
}

void msm_unregister_vm_event(struct device *dev, struct device *client_dev)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct drm_device *ddev = platform_get_drvdata(pdev);
	struct msm_drm_private *priv = ddev->dev_private;
	struct msm_vm_client_entry *client_entry, *tmp;

	mutex_lock(&priv->vm_client_lock);

	list_for_each_entry_safe(client_entry, tmp, &priv->vm_client_list,
				 list) {
		if (client_entry->dev == client_dev) {
			list_del(&client_entry->list);
			kfree(client_entry);
			break;
		}
	}

	mutex_unlock(&priv->vm_client_lock);
}
#else
int msm_register_vm_event(struct device *dev, struct device *client_dev,
			  struct msm_vm_ops *ops, void *priv_data)
{
	return -EOPNOTSUPP;
}

void msm_unregister_vm_event(struct device *dev, struct device *client_dev)
{
}
#endif
EXPORT_SYMBOL_GPL(msm_register_vm_event);
EXPORT_SYMBOL_GPL(msm_unregister_vm_event);
