if ((ret = init_static_fs_python()) < 0) goto err;
if ((ret = init_static_fs_lib()) < 0) goto err;
if ((ret = init_static_fs_dependencies()) < 0) goto err;
